#include "SuburbStreet.h"

#include "Components/SplineComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

static bool StripCorners(const ASuburbStreet& St, const FStreetStrip& Strip, FVector& L0, FVector& R0, FVector& L1, FVector& R1);

namespace
{
	enum ESection : int32
	{
		SecRoad = 0,
		SecLane,
		SecSidewalk,
		SecJoints,
		SecGrass,
		SecStone,
		SecWalk,
		SecDriveway,
		SecEndRoad,
		SecEndPaint,
		SecEndWalk,
		SecCurb,
		SecEndCurb,
	};

	// Front face of triangle (A, B, C) in Unreal: normal = (B - A) ^ (C - A). Flip if every face turns out inside-out.
	constexpr bool bFlipWinding = true;

	struct FMeshBuild
	{
		TArray<FVector> V;
		TArray<int32> I;
		TArray<FVector> N;
		TArray<FVector2D> UV;
		TArray<FProcMeshTangent> Tan;

		static FVector2D MakeUV(const FVector& P, const FVector& Normal, FVector& OutTangent)
		{
			if (FMath::Abs(Normal.Z) > 0.7f)
			{
				OutTangent = FVector(1, 0, 0);
				return FVector2D(P.X, P.Y) / 100.f;
			}
			FVector Across = FVector::CrossProduct(FVector::UpVector, Normal).GetSafeNormal();
			if (Across.IsNearlyZero())
			{
				Across = FVector(1, 0, 0);
			}
			OutTangent = Across;
			return FVector2D(FVector::DotProduct(P, Across), -P.Z) / 100.f;
		}

		int32 Add(const FVector& P, const FVector& Normal)
		{
			FVector T;
			const FVector2D Coord = MakeUV(P, Normal, T);
			V.Add(P);
			N.Add(Normal);
			UV.Add(Coord);
			Tan.Add(FProcMeshTangent(T, false));
			return V.Num() - 1;
		}

		void Tri(int32 A, int32 B, int32 C, const FVector& Want)
		{
			const FVector Face = FVector::CrossProduct(V[B] - V[A], V[C] - V[A]);
			bool bSwap = FVector::DotProduct(Face, Want) < 0.f;
			if (bFlipWinding)
			{
				bSwap = !bSwap;
			}
			I.Add(A);
			I.Add(bSwap ? C : B);
			I.Add(bSwap ? B : C);
		}

		/** Quad a-b-c-d (in order around the edge), flat-shaded, facing Want. */
		void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Want)
		{
			FVector Normal = FVector::CrossProduct(B - A, C - A);
			if (Normal.SizeSquared() < 1e-6f)
			{
				Normal = FVector::CrossProduct(C - A, D - A);
			}
			Normal = Normal.GetSafeNormal();
			if (FVector::DotProduct(Normal, Want) < 0.f)
			{
				Normal = -Normal;
			}
			if (Normal.IsNearlyZero())
			{
				return;
			}
			const int32 IA = Add(A, Normal), IB = Add(B, Normal), IC = Add(C, Normal), ID = Add(D, Normal);
			Tri(IA, IB, IC, Normal);
			Tri(IA, IC, ID, Normal);
		}

		/** Box from a local frame (origin O, axes X/Y horizontal), spanning [X0,X1] x [Y0,Y1] x [Z0,Z1]. No bottom face. */
		void Box(const FVector& O, const FVector& X, const FVector& Y, float X0, float X1, float Y0, float Y1, float Z0, float Z1)
		{
			auto P = [&](float A, float B, float Z) { return FVector(O.X, O.Y, 0.f) + X * A + Y * B + FVector(0, 0, Z); };
			Quad(P(X0, Y0, Z1), P(X1, Y0, Z1), P(X1, Y1, Z1), P(X0, Y1, Z1), FVector::UpVector);
			Quad(P(X0, Y0, Z0), P(X1, Y0, Z0), P(X1, Y0, Z1), P(X0, Y0, Z1), -Y);
			Quad(P(X0, Y1, Z0), P(X1, Y1, Z0), P(X1, Y1, Z1), P(X0, Y1, Z1), Y);
			Quad(P(X0, Y0, Z0), P(X0, Y1, Z0), P(X0, Y1, Z1), P(X0, Y0, Z1), -X);
			Quad(P(X1, Y0, Z0), P(X1, Y1, Z0), P(X1, Y1, Z1), P(X1, Y0, Z1), X);
		}
	};

	void Commit(UProceduralMeshComponent* Mesh, int32 Section, const FMeshBuild& B, bool bCollide, UMaterialInterface* Mat)
	{
		if (B.I.Num() == 0)
		{
			return;
		}
		Mesh->CreateMeshSection(Section, B.V, B.I, B.N, B.UV, TArray<FColor>(), B.Tan, bCollide);
		Mesh->SetMaterial(Section, Mat);
	}
}

ASuburbStreet::ASuburbStreet()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("RoadSpline"));
	Spline->SetupAttachment(RootComponent);
	Spline->ClearSplinePoints(false);
	Spline->AddSplinePoint(FVector(-3000.f, 0.f, 0.f), ESplineCoordinateSpace::Local, false);
	Spline->AddSplinePoint(FVector(3000.f, 0.f, 0.f), ESplineCoordinateSpace::Local, true);

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("StreetMesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->bUseAsyncCooking = true;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

UMaterialInterface* ASuburbStreet::ColorMaterial(const FLinearColor& Color)
{
	static const TCHAR* BasePath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	UMaterialInterface* Base = FindObject<UMaterialInterface>(nullptr, BasePath);
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr, BasePath);
	}
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, this);
	Mid->SetVectorParameterValue(TEXT("Color"), Color);
	return Mid;
}

void ASuburbStreet::BuildSamples()
{
	Samples.Reset();
	Length = Spline->GetSplineLength();
	const float Step = FMath::Max(10.f, RowSpacing);
	const int32 Count = FMath::Max(2, FMath::CeilToInt(Length / Step) + 1);
	for (int32 i = 0; i < Count; ++i)
	{
		FSample Smp;
		Smp.S = FMath::Min(i * Step, Length);
		Smp.P = Spline->GetLocationAtDistanceAlongSpline(Smp.S, ESplineCoordinateSpace::Local);
		Smp.P.Z = 0.f;
		FVector T = Spline->GetDirectionAtDistanceAlongSpline(Smp.S, ESplineCoordinateSpace::Local);
		T.Z = 0.f;
		Smp.T = T.GetSafeNormal();
		Smp.R = FVector(-Smp.T.Y, Smp.T.X, 0.f);
		Samples.Add(Smp);
	}
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const int32 A = FMath::Max(0, i - 1), B = FMath::Min(Samples.Num() - 1, i + 1);
		const float DS = Samples[B].S - Samples[A].S;
		Samples[i].Turn = DS > 1.f ? FVector::DotProduct(Samples[B].T - Samples[A].T, Samples[i].R) / DS : 0.f;
	}
	DriveCuts.Reset();
	for (const FStreetStrip& Strip : Strips)
	{
		if (!Strip.bDriveway)
		{
			continue;
		}
		FVector L0, R0, L1, R1;
		if (!StripCorners(*this, Strip, L0, R0, L1, R1))
		{
			continue;
		}
		// Drop the curb exactly across the trimmed road end of the driveway.
		const FTransform Xf = GetActorTransform();
		const FVector2D SL = ToStreetCoords(Xf.TransformPosition(L0)), SR = ToStreetCoords(Xf.TransformPosition(R0));
		DriveCuts.Add(FVector(0.5f * (SL.X + SR.X), SL.Y < 0.f ? -1.f : 1.f, 0.5f * FMath::Abs(SL.X - SR.X)));
	}
}

/**
 * Corners (street-local, Z = 0) of a paved strip: L0/R0 at the end nearest the road, L1/R1 at the far end.
 * A driveway that reaches the street gets each side edge trimmed (or extended) so its road end lies exactly on the curb
 * face (|D| = RoadHalfWidth), following the curve, so it never overlaps the asphalt. Returns true if it was trimmed.
 */
static bool StripCorners(const ASuburbStreet& St, const FStreetStrip& Strip, FVector& L0, FVector& R0, FVector& L1, FVector& R1)
{
	const FTransform Xf = St.GetActorTransform();
	FVector A = Xf.InverseTransformPosition(Strip.A), E = Xf.InverseTransformPosition(Strip.B);
	A.Z = E.Z = 0.f;
	FVector2D SA = St.ToStreetCoords(Strip.A), SE = St.ToStreetCoords(Strip.B);
	if (FMath::Abs(SE.Y) < FMath::Abs(SA.Y))
	{
		Swap(A, E);
		Swap(SA, SE);
	}
	const FVector Dir = (E - A).GetSafeNormal();
	const FVector Side = FVector(-Dir.Y, Dir.X, 0.f) * Strip.Width * 0.5f;
	L0 = A - Side;
	R0 = A + Side;
	L1 = E - Side;
	R1 = E + Side;
	const float Edge = St.RoadHalfWidth;
	if (!Strip.bDriveway || FMath::Abs(SA.Y) > St.SidewalkOuter + 300.f || FMath::Abs(SE.Y) < Edge + 50.f)
	{
		return false;
	}
	const float Sign = SE.Y < 0.f ? -1.f : 1.f;
	// Signed distance past the curb face on this side of the street (negative = over the road).
	auto Past = [&](const FVector& Q) { return Sign * St.ToStreetCoords(Xf.TransformPosition(Q)).Y - Edge; };
	auto Solve = [&](const FVector& P0, const FVector& P1, FVector& Out) -> bool
	{
		float Lo = -800.f, Hi = FVector::Dist2D(P0, P1) - 10.f;
		if (Hi <= Lo || Past(P0 + Dir * Lo) > 0.f || Past(P0 + Dir * Hi) < 0.f)
		{
			return false;
		}
		for (int32 It = 0; It < 40; ++It)
		{
			const float Mid = 0.5f * (Lo + Hi);
			(Past(P0 + Dir * Mid) < 0.f ? Lo : Hi) = Mid;
		}
		Out = P0 + Dir * Hi;
		return true;
	};
	FVector NL, NR;
	if (!Solve(L0, L1, NL) || !Solve(R0, R1, NR))
	{
		return false;
	}
	L0 = NL;
	R0 = NR;
	return true;
}

float ASuburbStreet::CurbDrop(float S, int32 Side) const
{
	float W = 0.f;
	for (const FVector& Cut : DriveCuts)
	{
		if (int32(Cut.Y) == Side)
		{
			W = FMath::Max(W, 1.f - FMath::SmoothStep(Cut.Z, Cut.Z + FMath::Max(1.f, DrivewayFlare), FMath::Abs(S - Cut.X)));
		}
	}
	return W;
}

void ASuburbStreet::SampleAt(float S, FVector& P, FVector& T, FVector& R) const
{
	if (Samples.Num() < 2)
	{
		P = FVector::ZeroVector;
		T = FVector(1, 0, 0);
		R = FVector(0, 1, 0);
		return;
	}
	const float Step = FMath::Max(10.f, RowSpacing);
	const float F = FMath::Clamp(S, 0.f, Length) / Step;
	const int32 A = FMath::Clamp(FMath::FloorToInt(F), 0, Samples.Num() - 2);
	const float Seg = FMath::Max(1e-3f, Samples[A + 1].S - Samples[A].S);
	const float Alpha = FMath::Clamp((FMath::Clamp(S, 0.f, Length) - Samples[A].S) / Seg, 0.f, 1.f);
	P = FMath::Lerp(Samples[A].P, Samples[A + 1].P, Alpha);
	T = FMath::Lerp(Samples[A].T, Samples[A + 1].T, Alpha).GetSafeNormal();
	R = FVector(-T.Y, T.X, 0.f);
}

float ASuburbStreet::ReachAt(float S, int32 Side) const
{
	if (Samples.Num() < 2)
	{
		return Reach;
	}
	const float Step = FMath::Max(10.f, RowSpacing);
	const int32 Idx = FMath::Clamp(FMath::RoundToInt(FMath::Clamp(S, 0.f, Length) / Step), 0, Samples.Num() - 1);
	// Look at the tightest bend nearby so the reach changes smoothly.
	float Turn = 0.f;
	for (int32 k = FMath::Max(0, Idx - 20); k <= FMath::Min(Samples.Num() - 1, Idx + 20); ++k)
	{
		Turn = FMath::Max(Turn, Samples[k].Turn * Side);
	}
	float R = Turn > 1e-6f ? FMath::Min(Reach, 0.9f / Turn) : Reach;
	// Hills near the edge push the ground out far enough that the rim never cuts into them.
	for (const FStreetHill& Hill : Hills)
	{
		if ((Hill.D < 0.f ? -1 : 1) != Side)
		{
			continue;
		}
		const float Span = Hill.TopRadius + Hill.Falloff;
		const float Need = FMath::Abs(Hill.D) + Span + RimBlend;
		const float W = 1.f - FMath::SmoothStep(Span, Span + 4000.f, FMath::Abs(S - Hill.S));
		R = FMath::Max(R, FMath::Lerp(R, Need, W));
	}
	return R;
}

float ASuburbStreet::RoadZ(float S) const
{
	const float F = FMath::SmoothStep(0.f, FMath::Max(1.f, EndSlope), FMath::Min(S, Length - S));
	return FMath::Lerp(BaseZ, 0.f, F);
}

float ASuburbStreet::LotWeight(const FStreetLot& Lot, float S) const
{
	const float H = LotBlend * 0.5f;
	return FMath::SmoothStep(Lot.SStart - H, Lot.SStart + H, S) * (1.f - FMath::SmoothStep(Lot.SEnd - H, Lot.SEnd + H, S));
}

int32 ASuburbStreet::StepCount(const FStreetLot& Lot) const
{
	const float Climb = Lot.Height > 0.f ? Lot.Height - CurbHeight : CurbHeight - Lot.Height;
	return FMath::Max(1, FMath::CeilToInt(Climb / StepRise));
}

float ASuburbStreet::WallD(const FStreetLot& Lot) const
{
	return Lot.Height > 0.f ? SidewalkOuter + StepCount(Lot) * StepTread : SidewalkOuter;
}

float ASuburbStreet::LotProfile(const FStreetLot& Lot, float D) const
{
	if (!HasWall(Lot))
	{
		return Lot.Height * FMath::SmoothStep(SidewalkOuter, SidewalkOuter + YardSlope, D);
	}
	const float Dw = WallD(Lot);
	return Lot.Height * FMath::Clamp((D - (Dw + 10.f)) / FMath::Max(1.f, WallThickness - 20.f), 0.f, 1.f);
}

float ASuburbStreet::GroundAt(float S, float D) const
{
	const int32 Side = D < 0.f ? -1 : 1;
	const float Abs = FMath::Abs(D);
	float Z = RoadZ(S);
	for (const FStreetLot& Lot : Lots)
	{
		if (Lot.Side == Side)
		{
			const float W = LotWeight(Lot, S);
			if (W > 0.f)
			{
				Z += W * LotProfile(Lot, Abs);
			}
		}
	}
	for (const FStreetHill& Hill : Hills)
	{
		const float Dist = FVector2D(S - Hill.S, D - Hill.D).Size();
		const float T = FMath::Clamp((Dist - Hill.TopRadius) / FMath::Max(1.f, Hill.Falloff), 0.f, 1.f);
		Z += Hill.Height * (1.f - T * T * T * (T * (T * 6.f - 15.f) + 10.f)); // smootherstep: no kink at the top or the foot
	}
	const float R = ReachAt(S, Side);
	return FMath::Lerp(Z, BaseZ, FMath::SmoothStep(R - RimBlend, R, Abs));
}

float ASuburbStreet::StairTopAt(const FVector2D& SD, bool& bOnStairs) const
{
	bOnStairs = false;
	const int32 Side = SD.Y < 0.f ? -1 : 1;
	const float D = FMath::Abs(SD.Y);
	for (const FStreetLot& Lot : Lots)
	{
		if (Lot.Side != Side || !HasWall(Lot) || FMath::Abs(SD.X - Lot.WalkS) > Lot.StairWidth * 0.5f)
		{
			continue;
		}
		const int32 Steps = StepCount(Lot);
		const float Street = RoadZ(Lot.WalkS);
		if (Lot.Height > 0.f)
		{
			const float D0 = SidewalkOuter, D1 = WallD(Lot) + WallThickness;
			if (D >= D0 && D <= D1)
			{
				const int32 K = FMath::Clamp(FMath::FloorToInt((D - D0) / StepTread), 0, Steps - 1);
				bOnStairs = true;
				return Street + CurbHeight + (K + 1) * (Lot.Height - CurbHeight) / Steps;
			}
		}
		else
		{
			const float D0 = SidewalkOuter + WallThickness, D1 = D0 + Steps * StepTread;
			if (D >= SidewalkOuter && D < D0)
			{
				bOnStairs = true;
				return Street + CurbHeight;
			}
			if (D >= D0 && D <= D1)
			{
				const int32 K = FMath::Clamp(FMath::FloorToInt((D - D0) / StepTread), 0, Steps - 1);
				bOnStairs = true;
				return Street + CurbHeight - (K + 1) * (CurbHeight - Lot.Height) / Steps;
			}
		}
	}
	return 0.f;
}

FVector2D ASuburbStreet::ToStreetCoords(const FVector& WorldLocation) const
{
	const FVector P = GetActorTransform().InverseTransformPosition(WorldLocation);
	if (Samples.Num() < 2)
	{
		return FVector2D(P.X, P.Y);
	}
	int32 Best = 0;
	float BestD = TNumericLimits<float>::Max();
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const float D = FVector::DistSquared2D(P, Samples[i].P);
		if (D < BestD)
		{
			BestD = D;
			Best = i;
		}
	}
	float BestS = Samples[Best].S;
	float BestDist = TNumericLimits<float>::Max();
	for (int32 A = FMath::Max(0, Best - 1); A < FMath::Min(Samples.Num() - 1, Best + 1); ++A)
	{
		const FVector Seg = Samples[A + 1].P - Samples[A].P;
		const float Len2 = FMath::Max(1e-3f, Seg.SizeSquared2D());
		const float T = FMath::Clamp(FVector::DotProduct(FVector(P.X, P.Y, 0) - Samples[A].P, Seg) / Len2, 0.f, 1.f);
		const FVector Q = Samples[A].P + Seg * T;
		const float Dist = FVector::DistSquared2D(P, Q);
		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestS = FMath::Lerp(Samples[A].S, Samples[A + 1].S, T);
		}
	}
	FVector C, T, R;
	SampleAt(BestS, C, T, R);
	return FVector2D(BestS, FVector::DotProduct(FVector(P.X, P.Y, 0.f) - C, R));
}

float ASuburbStreet::StreetLength() const
{
	return Length;
}

FRotator ASuburbStreet::StreetRotation(float S) const
{
	FVector P, T, R;
	SampleAt(S, P, T, R);
	const FVector W = GetActorTransform().TransformVectorNoScale(T);
	return FRotator(0.f, W.Rotation().Yaw, 0.f);
}

float ASuburbStreet::LotWallD(int32 LotIndex) const
{
	return Lots.IsValidIndex(LotIndex) && HasWall(Lots[LotIndex]) ? WallD(Lots[LotIndex]) : 0.f;
}

float ASuburbStreet::LotYardD(int32 LotIndex) const
{
	if (!Lots.IsValidIndex(LotIndex))
	{
		return SidewalkOuter;
	}
	const FStreetLot& Lot = Lots[LotIndex];
	if (!HasWall(Lot))
	{
		return SidewalkOuter + YardSlope;
	}
	return Lot.Height > 0.f ? WallD(Lot) + WallThickness : SidewalkOuter + WallThickness + StepCount(Lot) * StepTread;
}

FVector ASuburbStreet::StreetPoint(float S, float D) const
{
	FVector P, T, R;
	SampleAt(S, P, T, R);
	const FVector Local = P + R * D;
	FVector World = GetActorTransform().TransformPosition(FVector(Local.X, Local.Y, 0.f));
	World.Z = GetGroundZ(World);
	return World;
}

float ASuburbStreet::GetGroundZ(const FVector& WorldLocation) const
{
	const FVector2D SD = ToStreetCoords(WorldLocation);
	const float Abs = FMath::Abs(SD.Y);
	float Z;
	bool bStairs = false;
	const float StairZ = StairTopAt(SD, bStairs);
	const bool bPaved = SD.X >= GetRoadStartS() && SD.X <= GetRoadEndS();
	if (!bPaved)
	{
		Z = GroundAt(SD.X, SD.Y);
	}
	else if (Abs <= RoadHalfWidth)
	{
		Z = RoadZ(SD.X) + 1.f;
	}
	else if (Abs <= SidewalkOuter)
	{
		Z = RoadZ(SD.X) + SidewalkTop(SD.X, SD.Y < 0.f ? -1 : 1);
	}
	else if (bStairs)
	{
		Z = StairZ;
	}
	else
	{
		Z = GroundAt(SD.X, SD.Y);
	}
	return Z + GetActorLocation().Z;
}

bool ASuburbStreet::FindGroundZ(const UWorld* World, const FVector& WorldLocation, float& OutZ)
{
	if (!World)
	{
		return false;
	}
	for (TActorIterator<ASuburbStreet> It(const_cast<UWorld*>(World)); It; ++It)
	{
		const ASuburbStreet* Street = *It;
		if (Street->Samples.Num() < 2)
		{
			continue;
		}
		const FVector2D SD = Street->ToStreetCoords(WorldLocation);
		if (SD.X <= 0.f || SD.X >= Street->Length || FMath::Abs(SD.Y) > Street->ReachAt(SD.X, SD.Y < 0.f ? -1 : 1))
		{
			continue;
		}
		OutZ = Street->GetGroundZ(WorldLocation);
		return true;
	}
	return false;
}

void ASuburbStreet::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildSamples();
	Mesh->ClearAllMeshSections();
	if (Samples.Num() < 2)
	{
		return;
	}

	// Rows: every sample, plus the edges of each stair opening so the wall gaps line up exactly.
	TArray<float> Rows;
	for (const FSample& Smp : Samples)
	{
		Rows.Add(Smp.S);
	}
	for (const FStreetLot& Lot : Lots)
	{
		if (HasWall(Lot))
		{
			Rows.Add(Lot.WalkS - Lot.StairWidth * 0.5f);
			Rows.Add(Lot.WalkS + Lot.StairWidth * 0.5f);
		}
	}
	const float S0 = GetRoadStartS(), S1 = GetRoadEndS();
	Rows.Add(S0);
	Rows.Add(S1);
	Rows.Sort();
	{
		TArray<float> Unique;
		for (float S : Rows)
		{
			if (S >= 0.f && S <= Length && (Unique.Num() == 0 || S - Unique.Last() > 1.f))
			{
				Unique.Add(S);
			}
		}
		Rows = MoveTemp(Unique);
	}
	const int32 NR = Rows.Num();
	TArray<FVector> RP, RT, RR;
	RP.SetNum(NR);
	RT.SetNum(NR);
	RR.SetNum(NR);
	for (int32 i = 0; i < NR; ++i)
	{
		SampleAt(Rows[i], RP[i], RT[i], RR[i]);
	}
	auto At = [&](int32 Row, float D, float Z) { return RP[Row] + RR[Row] * D + FVector(0, 0, Z); };

	// --- Road ---------------------------------------------------------------------------------------------------
	{
		FMeshBuild B;
		for (int32 i = 0; i + 1 < NR; ++i)
		{
			if (Rows[i] < S0 - 0.5f || Rows[i + 1] > S1 + 0.5f) continue;
			const float Z0 = RoadZ(Rows[i]) + 1.f, Z1 = RoadZ(Rows[i + 1]) + 1.f;
			B.Quad(At(i, -RoadHalfWidth, Z0), At(i + 1, -RoadHalfWidth, Z1), At(i + 1, RoadHalfWidth, Z1), At(i, RoadHalfWidth, Z0), FVector::UpVector);
		}
		UMaterialInterface* Mat = RoadMaterial ? RoadMaterial.Get() : ColorMaterial(FLinearColor(0.08f, 0.08f, 0.09f));
		Commit(Mesh, SecRoad, B, true, Mat);
	}

	// --- Dashed center line -------------------------------------------------------------------------------------
	{
		FMeshBuild B;
		for (float D0 = S0 + 150.f; D0 + 300.f < S1; D0 += 600.f)
		{
			for (float S = D0; S < D0 + 300.f - 1.f; S += 50.f)
			{
				const float Sb = FMath::Min(S + 50.f, D0 + 300.f);
				FVector P0, T0, R0, P1, T1, R1;
				SampleAt(S, P0, T0, R0);
				SampleAt(Sb, P1, T1, R1);
				const FVector Z0(0, 0, RoadZ(S) + 1.6f), Z1(0, 0, RoadZ(Sb) + 1.6f);
				B.Quad(P0 - R0 * 7.5f + Z0, P1 - R1 * 7.5f + Z1, P1 + R1 * 7.5f + Z1, P0 + R0 * 7.5f + Z0, FVector::UpVector);
			}
		}
		UMaterialInterface* Mat;
		if (RoadMaterial)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(RoadMaterial, this);
			Paint->SetScalarParameterValue(TEXT("Paint"), 1.f);
			Mat = Paint;
		}
		else
		{
			Mat = ColorMaterial(LaneColor);
		}
		Commit(Mesh, SecLane, B, false, Mat);
	}

	// --- Curbs and sidewalks (with expansion joints) ------------------------------------------------------------
	{
		FMeshBuild B, J, K;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const FVector Out = FVector::UpVector; // placeholder for readability
			for (int32 i = 0; i + 1 < NR; ++i)
			{
				if (Rows[i] < S0 - 0.5f || Rows[i + 1] > S1 + 0.5f) continue;
				const float Z0 = RoadZ(Rows[i]), Z1 = RoadZ(Rows[i + 1]);
				const float H0 = SidewalkTop(Rows[i], Side), H1 = SidewalkTop(Rows[i + 1], Side);
				const float In = Side * RoadHalfWidth, Edge = Side * SidewalkOuter;
				const FVector InWant = -RR[i] * Side, OutWant = RR[i] * Side;
				// Curb face and curb top (curb section), sidewalk top and outer face (sidewalk section).
				const float Cb = In + Side * CurbWidth;
				K.Quad(At(i, In, Z0 + 1.f), At(i + 1, In, Z1 + 1.f), At(i + 1, In, Z1 + H1), At(i, In, Z0 + H0), InWant);
				K.Quad(At(i, In, Z0 + H0), At(i + 1, In, Z1 + H1), At(i + 1, Cb, Z1 + H1), At(i, Cb, Z0 + H0), Out);
				B.Quad(At(i, Cb, Z0 + H0), At(i + 1, Cb, Z1 + H1), At(i + 1, Edge, Z1 + H1), At(i, Edge, Z0 + H0), Out);
				B.Quad(At(i, Edge, Z0 - 30.f), At(i + 1, Edge, Z1 - 30.f), At(i + 1, Edge, Z1 + H1), At(i, Edge, Z0 + H0), OutWant);
			}
			for (float S = S0 + 75.f; S < S1; S += 150.f)
			{
				if (CurbDrop(S, Side) > 0.f) continue;    // no joint lines across a driveway crossing
				FVector P, T, R;
				SampleAt(S, P, T, R);
				const float Z = RoadZ(S) + CurbHeight + 0.3f;
				const FVector A = P + R * Side * (RoadHalfWidth + CurbWidth), C = P + R * Side * SidewalkOuter;
				J.Quad(A - T * 1.5f + FVector(0, 0, Z), A + T * 1.5f + FVector(0, 0, Z), C + T * 1.5f + FVector(0, 0, Z), C - T * 1.5f + FVector(0, 0, Z), FVector::UpVector);
			}
		}
		Commit(Mesh, SecSidewalk, B, true, SidewalkMaterial ? SidewalkMaterial.Get() : ColorMaterial(ConcreteColor));
		if (bSidewalkJoints)
		{
			Commit(Mesh, SecJoints, J, false, ColorMaterial(JointColor));
		}
		Commit(Mesh, SecCurb, K, true, CurbMaterial ? CurbMaterial.Get() : ColorMaterial(CurbColor));
	}

	// --- Ground on both sides -----------------------------------------------------------------------------------
	{
		FMeshBuild B;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			// Columns start at the road center so the ground also covers the old road line past the paved ends.
			TArray<float> Cols = { 0.f, 100.f, 200.f, 300.f, RoadHalfWidth - 10.f, SidewalkOuter - 10.f, SidewalkOuter };
			for (float D = SidewalkOuter + 50.f; D < SidewalkOuter + YardSlope + 1.f; D += 50.f) Cols.Add(D);
			for (float D = 1000.f; D < 2400.f; D += 100.f) Cols.Add(D);
			float MaxReach = Reach;
			for (const FStreetHill& Hill : Hills)
			{
				if ((Hill.D < 0.f ? -1 : 1) == Side)
				{
					MaxReach = FMath::Max(MaxReach, FMath::Abs(Hill.D) + Hill.TopRadius + Hill.Falloff + RimBlend);
				}
			}
			for (float D = 2400.f; D < MaxReach; D += 200.f) Cols.Add(D);
			Cols.Add(MaxReach);
			for (const FStreetLot& Lot : Lots)
			{
				if (Lot.Side == Side && HasWall(Lot))
				{
					const float Dw = WallD(Lot);
					Cols.Append({ Dw, Dw + 10.f, Dw + WallThickness - 10.f, Dw + WallThickness });
					if (Lot.Height > 0.f)
					{
						for (float D = SidewalkOuter + 50.f; D < Dw; D += 100.f) Cols.Add(D);
					}
				}
			}
			Cols.Sort();
			TArray<float> C;
			for (float D : Cols)
			{
				if (C.Num() == 0 || D - C.Last() > 0.5f)
				{
					C.Add(D);
				}
			}
			const int32 NC = C.Num();
			const int32 Base = B.V.Num();
			TArray<float> RowReach;
			RowReach.SetNum(NR);
			for (int32 i = 0; i < NR; ++i)
			{
				RowReach[i] = ReachAt(Rows[i], Side);
				for (int32 j = 0; j < NC; ++j)
				{
					const float D = FMath::Min(C[j], RowReach[i]);
					// Tuck the ground well under the paved road so the two never flicker.
					const bool bUnderRoad = Rows[i] >= S0 && Rows[i] <= S1 && D < SidewalkOuter - 5.f;
					const FVector P = At(i, Side * D, GroundAt(Rows[i], Side * D) - (bUnderRoad ? 20.f : 0.f));
					B.V.Add(P);
					B.N.Add(FVector::UpVector);
					B.UV.Add(FVector2D(P.X, P.Y) / 200.f);
					B.Tan.Add(FProcMeshTangent(FVector(1, 0, 0), false));
				}
			}
			// Smooth normals from neighbours.
			for (int32 i = 0; i < NR; ++i)
			{
				for (int32 j = 0; j < NC; ++j)
				{
					const FVector& L = B.V[Base + i * NC + FMath::Max(0, j - 1)];
					const FVector& Rt = B.V[Base + i * NC + FMath::Min(NC - 1, j + 1)];
					const FVector& Dn = B.V[Base + FMath::Max(0, i - 1) * NC + j];
					const FVector& Up = B.V[Base + FMath::Min(NR - 1, i + 1) * NC + j];
					FVector Nrm = FVector::CrossProduct(Up - Dn, Rt - L).GetSafeNormal();
					if (Nrm.Z < 0.f) Nrm = -Nrm;
					B.N[Base + i * NC + j] = Nrm.IsNearlyZero() ? FVector::UpVector : Nrm;
				}
			}
			for (int32 i = 0; i + 1 < NR; ++i)
			{
				for (int32 j = 0; j + 1 < NC; ++j)
				{
					const int32 A = Base + i * NC + j, Bb = A + 1, Cc = A + NC + 1, D = A + NC;
					B.Tri(A, D, Cc, FVector::UpVector);
					B.Tri(A, Cc, Bb, FVector::UpVector);
				}
			}
		}
		Commit(Mesh, SecGrass, B, true, GrassMaterial ? GrassMaterial.Get() : ColorMaterial(GrassColor));
	}

	// --- Retaining walls and stairs -----------------------------------------------------------------------------
	{
		FMeshBuild B;
		for (const FStreetLot& Lot : Lots)
		{
			if (!HasWall(Lot))
			{
				continue;
			}
			const int32 Side = Lot.Side;
			const bool bRaised = Lot.Height > 0.f;
			const float Dw = WallD(Lot), Db = Dw + WallThickness;
			const float From = Lot.SStart - LotBlend * 0.5f, To = Lot.SEnd + LotBlend * 0.5f;
			TArray<int32> Idx;
			TArray<float> Top, Bot;
			TArray<bool> Ok;
			for (int32 i = 0; i < NR; ++i)
			{
				if (Rows[i] < From || Rows[i] > To)
				{
					continue;
				}
				const float Front = GroundAt(Rows[i], Side * (Dw - 1.f));
				const float Back = GroundAt(Rows[i], Side * (Db + 1.f));
				const float Street = RoadZ(Rows[i]);
				Idx.Add(i);
				if (bRaised)
				{
					Ok.Add(Back - Front >= 12.f);
					Top.Add(Back + 10.f);
					Bot.Add(Front - 30.f);
				}
				else
				{
					Ok.Add(Front - Back >= 12.f);
					Top.Add(Street + CurbHeight + FMath::Clamp(Front - Back, 0.f, 45.f));
					Bot.Add(Back - 30.f);
				}
			}
			const float GapLo = Lot.WalkS - Lot.StairWidth * 0.5f + 0.5f, GapHi = Lot.WalkS + Lot.StairWidth * 0.5f - 0.5f;
			auto Built = [&](int32 k) // segment between Idx[k] and Idx[k+1]
			{
				if (k < 0 || k + 1 >= Idx.Num() || !Ok[k] || !Ok[k + 1])
				{
					return false;
				}
				const float Mid = 0.5f * (Rows[Idx[k]] + Rows[Idx[k + 1]]);
				return Mid < GapLo || Mid > GapHi;
			};
			for (int32 k = 0; k + 1 < Idx.Num(); ++k)
			{
				if (!Built(k))
				{
					continue;
				}
				const int32 a = Idx[k], b = Idx[k + 1];
				const FVector ToRoad = -RR[a] * Side, ToLot = RR[a] * Side;
				B.Quad(At(a, Side * Dw, Bot[k]), At(b, Side * Dw, Bot[k + 1]), At(b, Side * Dw, Top[k + 1]), At(a, Side * Dw, Top[k]), ToRoad);
				B.Quad(At(a, Side * Db, Bot[k]), At(b, Side * Db, Bot[k + 1]), At(b, Side * Db, Top[k + 1]), At(a, Side * Db, Top[k]), ToLot);
				B.Quad(At(a, Side * Dw, Top[k]), At(b, Side * Dw, Top[k + 1]), At(b, Side * Db, Top[k + 1]), At(a, Side * Db, Top[k]), FVector::UpVector);
				if (!Built(k - 1))
				{
					B.Quad(At(a, Side * Dw, Bot[k]), At(a, Side * Db, Bot[k]), At(a, Side * Db, Top[k]), At(a, Side * Dw, Top[k]), -RT[a]);
				}
				if (!Built(k + 1))
				{
					B.Quad(At(b, Side * Dw, Bot[k + 1]), At(b, Side * Db, Bot[k + 1]), At(b, Side * Db, Top[k + 1]), At(b, Side * Dw, Top[k + 1]), RT[b]);
				}
			}

			// Stairs, square to the road at WalkS.
			FVector P, T, R;
			SampleAt(Lot.WalkS, P, T, R);
			const FVector OutDir = R * Side;
			const float Street = RoadZ(Lot.WalkS);
			const int32 Steps = StepCount(Lot);
			const float Hw = Lot.StairWidth * 0.5f;
			if (bRaised)
			{
				const float Rise = (Lot.Height - CurbHeight) / Steps;
				for (int32 k = 0; k < Steps; ++k)
				{
					B.Box(P, T, OutDir, -Hw, Hw, SidewalkOuter + k * StepTread, Db, Street - 30.f, Street + CurbHeight + (k + 1) * Rise);
				}
			}
			else
			{
				const float Rise = (CurbHeight - Lot.Height) / Steps;
				const float D0 = SidewalkOuter + WallThickness;
				B.Box(P, T, OutDir, -Hw, Hw, SidewalkOuter - 5.f, D0, Street + Lot.Height - 30.f, Street + CurbHeight);
				for (int32 k = 0; k < Steps; ++k)
				{
					B.Box(P, T, OutDir, -Hw, Hw, D0 - 1.f, D0 + (k + 1) * StepTread, Street + Lot.Height - 30.f, Street + CurbHeight - (k + 1) * Rise);
				}
			}
		}
		UMaterialInterface* Stone = StoneMaterial.Get();
		if (!Stone)
		{
			const TCHAR* StonePath = TEXT("/Game/StarterContent/Materials/M_Brick_Cut_Stone.M_Brick_Cut_Stone");
			Stone = FindObject<UMaterialInterface>(nullptr, StonePath);
			if (!Stone) Stone = LoadObject<UMaterialInterface>(nullptr, StonePath, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Stone) Stone = ColorMaterial(FLinearColor(0.4f, 0.38f, 0.35f));
		}
		Commit(Mesh, SecStone, B, true, Stone);
	}

	// --- Front walks and driveways, draped over the ground ------------------------------------------------------
	{
		FMeshBuild Walk, Drive;
		const FTransform Xf = GetActorTransform();
		for (const FStreetStrip& Strip : Strips)
		{
			FMeshBuild& B = Strip.bDriveway ? Drive : Walk;
			const float Lift = Strip.bDriveway ? 2.f : 3.f;
			FVector CL0, CR0, CL1, CR1;
			StripCorners(*this, Strip, CL0, CR0, CL1, CR1);
			const FVector Side = (CR1 - CL1) * 0.5f;
			const int32 N = FMath::Max(1, FMath::CeilToInt(FMath::Max(FVector::Dist(CL0, CL1), FVector::Dist(CR0, CR1)) / 50.f));
			auto Z = [&](const FVector& Q) { return GetGroundZ(Xf.TransformPosition(Q)) - Xf.GetLocation().Z + Lift; };
			for (int32 k = 0; k < N; ++k)
			{
				const float F0 = float(k) / N, F1 = float(k + 1) / N;
				const FVector L0 = FMath::Lerp(CL0, CL1, F0), R0 = FMath::Lerp(CR0, CR1, F0), L1 = FMath::Lerp(CL0, CL1, F1), R1 = FMath::Lerp(CR0, CR1, F1);
				const FVector L0z = L0 + FVector(0, 0, Z(L0)), R0z = R0 + FVector(0, 0, Z(R0)), L1z = L1 + FVector(0, 0, Z(L1)), R1z = R1 + FVector(0, 0, Z(R1));
				B.Quad(L0z, L1z, R1z, R0z, FVector::UpVector);
				B.Quad(L0z - FVector(0, 0, 12.f), L1z - FVector(0, 0, 12.f), L1z, L0z, -Side);
				B.Quad(R0z - FVector(0, 0, 12.f), R1z - FVector(0, 0, 12.f), R1z, R0z, Side);
			}
		}
		Commit(Mesh, SecWalk, Walk, true, WalkMaterial ? WalkMaterial.Get() : ColorMaterial(WalkColor));
		Commit(Mesh, SecDriveway, Drive, true, DrivewayMaterial ? DrivewayMaterial.Get() : ColorMaterial(ConcreteColor * 0.92f));
	}

	{
		UMaterialInterface* EndPaint;
		if (RoadMaterial)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(RoadMaterial, this);
			Paint->SetScalarParameterValue(TEXT("Paint"), 1.f);
			EndPaint = Paint;
		}
		else
		{
			EndPaint = ColorMaterial(LaneColor);
		}
		BuildEnds(RoadMaterial ? RoadMaterial.Get() : ColorMaterial(FLinearColor(0.08f, 0.08f, 0.09f)), EndPaint,
			SidewalkMaterial ? SidewalkMaterial.Get() : ColorMaterial(ConcreteColor),
			CurbMaterial ? CurbMaterial.Get() : ColorMaterial(CurbColor));
	}
}

// --- Street ends: cul-de-sac before S = 0, four-way crossing after S = Length --------------------------------------
namespace
{
	/** A curb line seen from the road: points with the direction pointing away from the road (into the sidewalk). */
	struct FCurbLine
	{
		TArray<FVector2D> P;
		TArray<FVector2D> Out;

		void Add(const FVector2D& Point, const FVector2D& Dir)
		{
			if (P.Num() > 0 && FVector2D::Distance(P.Last(), Point) < 1.f)
			{
				return;
			}
			P.Add(Point);
			Out.Add(Dir.GetSafeNormal());
		}

		/** Arc around Center from angle A0 to A1 (degrees); bTowardCenter = the sidewalk is on the center side. */
		void Arc(const FVector2D& Center, float Radius, float A0, float A1, bool bTowardCenter, int32 Steps)
		{
			for (int32 k = 0; k <= Steps; ++k)
			{
				const float A = FMath::DegreesToRadians(FMath::Lerp(A0, A1, float(k) / Steps));
				const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
				Add(Center + Dir * Radius, bTowardCenter ? -Dir : Dir);
			}
		}
	};
}

float ASuburbStreet::TerrainAtLocal(const FVector& LocalXY) const
{
	const FVector2D SD = ToStreetCoords(GetActorTransform().TransformPosition(FVector(LocalXY.X, LocalXY.Y, 0.f)));
	if (SD.X <= 0.f || SD.X >= Length)
	{
		return BaseZ;
	}
	return GroundAt(SD.X, SD.Y);
}

FTransform ASuburbStreet::GetIntersectionTransform() const
{
	FVector P, T, R;
	const float S1 = GetRoadEndS();
	SampleAt(S1, P, T, R);
	const FVector O = P + T * (RoadHalfWidth + CornerRadius) + FVector(0, 0, RoadZ(S1));
	return FTransform(FRotationMatrix::MakeFromXY(T, R).Rotator(), O) * GetActorTransform();
}

FTransform ASuburbStreet::GetCulDeSacTransform() const
{
	FVector P, T, R;
	const float S0 = GetRoadStartS();
	SampleAt(S0, P, T, R);
	const float W = RoadHalfWidth, Rb = CulDeSacRadius, Rf = CulDeSacFillet;
	const float Xb = FMath::Sqrt(FMath::Max(1.f, FMath::Square(Rb + Rf) - FMath::Square(W + Rf)));
	const FVector O = P - T * Xb + FVector(0, 0, RoadZ(S0));
	return FTransform(FRotationMatrix::MakeFromXY(T, R).Rotator(), O) * GetActorTransform();
}

void ASuburbStreet::BuildEnds(UMaterialInterface* RoadMat, UMaterialInterface* PaintMat, UMaterialInterface* WalkMat, UMaterialInterface* CurbMat)
{
	FMeshBuild Road, Paint, Walk, Curb;
	const float W = RoadHalfWidth;
	const float SW = SidewalkOuter - RoadHalfWidth;
	// Everything here is draped over the ground, so roads leaving town follow the land down.
	FVector O, X, Y;
	auto Pt = [&](const FVector2D& Q, float Lift)
	{
		const FVector L = O + X * Q.X + Y * Q.Y;
		// Paint that reaches back onto the main street (the stop line) sits on that road, not on the terrain.
		const FVector2D SD = ToStreetCoords(GetActorTransform().TransformPosition(FVector(L.X, L.Y, 0.f)));
		if (SD.X > GetRoadStartS() + 1.f && SD.X < GetRoadEndS() - 1.f && FMath::Abs(SD.Y) <= RoadHalfWidth)
		{
			return FVector(L.X, L.Y, RoadZ(SD.X) + 1.f + (Lift - 3.f));
		}
		return FVector(L.X, L.Y, TerrainAtLocal(L) + Lift);
	};

	auto Ribbon = [&](const FCurbLine& L)
	{
		for (int32 i = 0; i + 1 < L.P.Num(); ++i)
		{
			const FVector2D A = L.P[i], B = L.P[i + 1];
			const FVector2D Ao = A + L.Out[i] * SW, Bo = B + L.Out[i + 1] * SW;
			const FVector2D Mid = (L.Out[i] + L.Out[i + 1]) * 0.5f;
			const FVector OutW = (X * Mid.X + Y * Mid.Y).GetSafeNormal();
			const float Za = Pt(A, 0.f).Z, Zb = Pt(B, 0.f).Z;
			auto At = [&](const FVector2D& Q, float Zbase, float H) { const FVector L3 = O + X * Q.X + Y * Q.Y; return FVector(L3.X, L3.Y, Zbase + H); };
			const FVector2D Ac = A + L.Out[i] * CurbWidth, Bc = B + L.Out[i + 1] * CurbWidth;
			Curb.Quad(At(A, Za, 2.f), At(B, Zb, 2.f), At(B, Zb, CurbHeight), At(A, Za, CurbHeight), -OutW);
			Curb.Quad(At(A, Za, CurbHeight), At(B, Zb, CurbHeight), At(Bc, Zb, CurbHeight), At(Ac, Za, CurbHeight), FVector::UpVector);
			Walk.Quad(At(Ac, Za, CurbHeight), At(Bc, Zb, CurbHeight), At(Bo, Zb, CurbHeight), At(Ao, Za, CurbHeight), FVector::UpVector);
			Walk.Quad(At(Ao, Za, -30.f), At(Bo, Zb, -30.f), At(Bo, Zb, CurbHeight), At(Ao, Za, CurbHeight), OutW);
		}
	};
	// Flat quad A-B-C-D subdivided along A->B into ~200 cm pieces.
	auto Strip = [&](FMeshBuild& B, float Lift, const FVector2D& A, const FVector2D& Bq, const FVector2D& C, const FVector2D& D)
	{
		const int32 N = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(A, Bq) / 200.f));
		for (int32 k = 0; k < N; ++k)
		{
			const float T0 = float(k) / N, T1 = float(k + 1) / N;
			const FVector2D A0 = FMath::Lerp(A, Bq, T0), A1 = FMath::Lerp(A, Bq, T1), D0 = FMath::Lerp(D, C, T0), D1 = FMath::Lerp(D, C, T1);
			B.Quad(Pt(A0, Lift), Pt(A1, Lift), Pt(D1, Lift), Pt(D0, Lift), FVector::UpVector);
		}
	};
	auto Fan = [&](FMeshBuild& B, float Lift, const FVector2D& Hub, const TArray<FVector2D>& Rim)
	{
		const int32 H = B.Add(Pt(Hub, Lift), FVector::UpVector);
		TArray<int32> Idx;
		for (const FVector2D& Q : Rim)
		{
			Idx.Add(B.Add(Pt(Q, Lift), FVector::UpVector));
		}
		for (int32 i = 0; i + 1 < Idx.Num(); ++i)
		{
			B.Tri(H, Idx[i], Idx[i + 1], FVector::UpVector);
		}
	};
	auto Dashes = [&](const FVector2D& A, const FVector2D& Dir, float Len)
	{
		const FVector2D Across(-Dir.Y, Dir.X);
		for (float D0 = 150.f; D0 + 300.f < Len; D0 += 600.f)
		{
			const FVector2D P0 = A + Dir * D0, P1 = A + Dir * (D0 + 300.f);
			Strip(Paint, 3.6f, P0 - Across * 7.5f, P1 - Across * 7.5f, P1 + Across * 7.5f, P0 + Across * 7.5f);
		}
	};
	auto Line = [](FCurbLine& L, const FVector2D& From, const FVector2D& To, const FVector2D& Out)
	{
		const int32 N = FMath::Max(1, FMath::CeilToInt(FVector2D::Distance(From, To) / 200.f));
		for (int32 k = 0; k <= N; ++k)
		{
			L.Add(FMath::Lerp(From, To, float(k) / N), Out);
		}
	};

	if (bCulDeSac)
	{
		FVector P, T, R;
		SampleAt(GetRoadStartS(), P, T, R);
		O = P; X = T; Y = R;
		const float Rb = CulDeSacRadius, Rf = CulDeSacFillet;
		const float Xb = FMath::Sqrt(FMath::Max(1.f, FMath::Square(Rb + Rf) - FMath::Square(W + Rf)));
		const FVector2D Cb(-Xb, 0.f);
		FCurbLine L;
		const float A1 = FMath::RadiansToDegrees(FMath::Atan2(-(W + Rf), -Xb));
		const float B1 = FMath::RadiansToDegrees(FMath::Atan2(W + Rf, Xb));
		L.Arc(FVector2D(0.f, W + Rf), Rf, -90.f, A1, true, 16);
		L.Arc(Cb, Rb, B1, 360.f - B1, false, 72);
		L.Arc(FVector2D(0.f, -(W + Rf)), Rf, -A1, 90.f, true, 16);
		Ribbon(L);
		TArray<FVector2D> Rim = L.P;
		Rim.Add(L.P[0]);
		Fan(Road, 3.f, Cb, Rim);
	}

	if (bIntersection)
	{
		FVector P, T, R;
		SampleAt(GetRoadEndS(), P, T, R);
		const float Rc = CornerRadius, E = W + Rc;
		O = P + T * E; X = T; Y = R;
		for (int32 Sx = -1; Sx <= 1; Sx += 2)
		{
			for (int32 Sy = -1; Sy <= 1; Sy += 2)
			{
				FCurbLine L;
				const float Through = Sx > 0 ? ThroughLength : 0.f;
				if (Through > 0.f)
				{
					Line(L, FVector2D(Sx * (E + Through), Sy * W), FVector2D(Sx * E, Sy * W), FVector2D(0.f, Sy));
				}
				const FVector2D Ac(Sx * E, Sy * E);
				const float A0 = FMath::RadiansToDegrees(FMath::Atan2(-Sy, 0.f));
				float A1 = FMath::RadiansToDegrees(FMath::Atan2(0.f, -Sx));
				while (A1 - A0 > 180.f) A1 -= 360.f;
				while (A0 - A1 > 180.f) A1 += 360.f;
				L.Arc(Ac, Rc, A0, A1, true, 16);
				Line(L, FVector2D(Sx * W, Sy * E), FVector2D(Sx * W, Sy * (E + CrossLength)), FVector2D(Sx, 0.f));
				Ribbon(L);
				TArray<FVector2D> Rim;
				for (int32 k = 0; k <= 16; ++k)
				{
					const float A = FMath::DegreesToRadians(FMath::Lerp(A0, A1, k / 16.f));
					Rim.Add(Ac + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rc);
				}
				Fan(Road, 3.f, FVector2D(Sx * W, Sy * W), Rim);
				Strip(Road, 3.f, FVector2D(-W, Sy * W), FVector2D(-W, Sy * (E + CrossLength)), FVector2D(W, Sy * (E + CrossLength)), FVector2D(W, Sy * W));
				Dashes(FVector2D(0.f, Sy * E), FVector2D(0.f, Sy), CrossLength);
			}
		}
		Strip(Road, 3.f, FVector2D(-E, -W), FVector2D(E + ThroughLength, -W), FVector2D(E + ThroughLength, W), FVector2D(-E, W));
		Dashes(FVector2D(E, 0.f), FVector2D(1.f, 0.f), ThroughLength);
		// Stop lines across the right-hand lane of each approach (traffic drives on the right).
		const float StopAt = E + 150.f, Hl = (W - 20.f) * 0.5f;
		auto Stop = [&](const FVector2D& Center, const FVector2D& AlongLine, const FVector2D& Thick)
		{
			Strip(Paint, 3.6f, Center - AlongLine - Thick, Center + AlongLine - Thick, Center + AlongLine + Thick, Center - AlongLine + Thick);
		};
		Stop(FVector2D(-StopAt, Hl + 5.f), FVector2D(0.f, Hl), FVector2D(15.f, 0.f));
		Stop(FVector2D(StopAt, -Hl - 5.f), FVector2D(0.f, Hl), FVector2D(15.f, 0.f));
		Stop(FVector2D(Hl + 5.f, StopAt), FVector2D(Hl, 0.f), FVector2D(0.f, 15.f));
		Stop(FVector2D(-Hl - 5.f, -StopAt), FVector2D(Hl, 0.f), FVector2D(0.f, 15.f));
	}

	Commit(Mesh, SecEndRoad, Road, true, RoadMat);
	Commit(Mesh, SecEndPaint, Paint, false, PaintMat);
	Commit(Mesh, SecEndWalk, Walk, true, WalkMat);
	Commit(Mesh, SecEndCurb, Curb, true, CurbMat);
}
