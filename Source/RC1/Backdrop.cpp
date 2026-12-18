#include "Backdrop.h"

#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

class FBackdropMesh
{
public:
	TArray<FVector> V;
	TArray<int32> I;
	TArray<FLinearColor> C;

	int32 Add(const FVector& P, const FLinearColor& Col)
	{
		V.Add(P);
		C.Add(Col);
		return V.Num() - 1;
	}

	/** Quad a-b-c-d; the materials are two-sided so winding doesn't matter. */
	void Quad(int32 A, int32 B, int32 Cc, int32 D)
	{
		I.Append({ A, B, Cc, A, Cc, D });
	}

	void Commit(UProceduralMeshComponent* Mesh, int32 Section, UMaterialInterface* Mat) const
	{
		if (I.Num() == 0)
		{
			return;
		}
		TArray<FVector> N;
		N.Init(FVector::UpVector, V.Num());
		Mesh->CreateMeshSection_LinearColor(Section, V, I, N, TArray<FVector2D>(), C, TArray<FProcMeshTangent>(), false);
		Mesh->SetMaterial(Section, Mat);
	}
};

namespace
{
	UMaterialInterface* LoadMat(const TCHAR* Path)
	{
		UMaterialInterface* M = FindObject<UMaterialInterface>(nullptr, Path);
		return M ? M : LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	/** Smooth 1D value noise in [0, 1]. */
	float Noise1(const TArray<float>& Table, float X)
	{
		const int32 N = Table.Num();
		const int32 I0 = FMath::FloorToInt(X);
		const float F = X - I0;
		const float A = Table[((I0 % N) + N) % N], B = Table[(((I0 + 1) % N) + N) % N];
		return FMath::Lerp(A, B, F * F * (3.f - 2.f * F));
	}
}

ABackdrop::ABackdrop()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Silhouettes"));
	Mesh->SetMobility(EComponentMobility::Static);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->SetTranslucentSortPriority(-5); // after the stars (-10), before the moon (10)
	RootComponent = Mesh;
}

FVector ABackdrop::OnArc(float T, float R, float Z) const
{
	const float Yaw = FMath::DegreesToRadians(CenterYaw + (T - 0.5f) * ArcDegrees);
	return FVector(FMath::Cos(Yaw) * R, FMath::Sin(Yaw) * R, Z);
}

void ABackdrop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Mesh->ClearAllMeshSections();
	FBackdropMesh Solid, Lights, Glow;
	if (Kind == EBackdropKind::Haze)
	{
		FBackdropMesh Haze;
		BuildHaze(Haze);
		Haze.Commit(Mesh, 0, LoadMat(TEXT("/Game/Suburb/Sky/M_BackdropHaze.M_BackdropHaze")));
		Mesh->SetTranslucentSortPriority(-4); // in front of the mountains and the city
		return;
	}
	Mesh->SetTranslucentSortPriority(-5);
	if (Kind == EBackdropKind::Mountains)
	{
		BuildMountains(Solid);
	}
	else
	{
		BuildCity(Solid, Lights, Glow);
	}
	UMaterialInterface* Flat = LoadMat(TEXT("/Game/Suburb/Sky/M_Backdrop.M_Backdrop"));
	UMaterialInterface* Add = LoadMat(TEXT("/Game/Suburb/Sky/M_BackdropGlow.M_BackdropGlow"));
	Solid.Commit(Mesh, 0, Flat);
	Lights.Commit(Mesh, 1, Flat);
	Glow.Commit(Mesh, 2, Add);
}

void ABackdrop::BuildHaze(FBackdropMesh& Haze)
{
	// Rows from below the horizon up to MaxHeight; alpha fades upward and toward both ends of the arc.
	const float Zs[] = { -20000.f, 0.f, MaxHeight * 0.12f, MaxHeight * 0.35f, MaxHeight };
	const float As[] = { 1.f, 1.f, 0.8f, 0.4f, 0.f };
	const int32 Rows = UE_ARRAY_COUNT(Zs);
	const int32 Steps = 96;
	for (int32 s = 0; s <= Steps; ++s)
	{
		const float T = float(s) / Steps;
		const float Edge = FMath::SmoothStep(0.f, 0.3f, T) * FMath::SmoothStep(0.f, 0.3f, 1.f - T);
		for (int32 r = 0; r < Rows; ++r)
		{
			FLinearColor C = FMath::Lerp(NearColor, FarColor, float(r) / (Rows - 1));
			C.A = HazeOpacity * As[r] * Edge;
			Haze.Add(OnArc(T, Radius, Zs[r]), C);
			if (s > 0 && r > 0)
			{
				const int32 Cur = s * Rows + r, Prev = (s - 1) * Rows + r;
				Haze.Quad(Prev - 1, Prev, Cur, Cur - 1);
			}
		}
	}
}

void ABackdrop::BuildMountains(FBackdropMesh& Solid)
{
	FRandomStream R(Seed);
	const int32 NumLayers = 3;
	const int32 Steps = 360;
	const float Bottom = -60000.f; // well below the horizon so no gap shows under the ridges
	for (int32 L = 0; L < NumLayers; ++L)
	{
		// Layer 0 is the farthest and tallest; nearer layers are lower, darker, and shift sideways.
		TArray<float> Table;
		for (int32 k = 0; k < 64; ++k)
		{
			Table.Add(R.FRand());
		}
		const float Dist = Radius * (1.f - 0.14f * L);
		const float HScale = MaxHeight * (1.f - 0.3f * L);
		const float A = float(L) / (NumLayers - 1);
		const FLinearColor Base = FMath::Lerp(FarColor, NearColor, A);
		const FLinearColor Peak = FMath::Lerp(PeakColor, NearColor * 1.4f, A);
		const float Offset = R.FRandRange(0.f, 40.f);
		int32 PrevTop = INDEX_NONE, PrevBot = INDEX_NONE;
		for (int32 s = 0; s <= Steps; ++s)
		{
			const float T = float(s) / Steps;
			const float X = Offset + T * (14.f + 6.f * L);
			// Ridged fractal: sharp peaks and valleys.
			float H = 0.f, Amp = 1.f, Freq = 1.f, Sum = 0.f;
			for (int32 o = 0; o < 4; ++o)
			{
				const float Nv = Noise1(Table, X * Freq + o * 17.3f);
				H += Amp * (1.f - FMath::Abs(Nv * 2.f - 1.f));
				Sum += Amp;
				Amp *= 0.5f;
				Freq *= 2.1f;
			}
			H = FMath::Pow(H / Sum, 1.6f);
			// Fade out at the ends of the arc.
			const float Edge = FMath::SmoothStep(0.f, 0.12f, T) * FMath::SmoothStep(0.f, 0.12f, 1.f - T);
			const float Z = HScale * (0.12f + 0.88f * H) * Edge;
			const float PeakMix = FMath::Clamp(H * 1.3f - 0.3f, 0.f, 1.f);
			const int32 Top = Solid.Add(OnArc(T, Dist, Z), FMath::Lerp(Base, Peak, PeakMix));
			const int32 Bot = Solid.Add(OnArc(T, Dist, Bottom), Base * 0.6f);
			if (PrevTop != INDEX_NONE)
			{
				Solid.Quad(PrevBot, PrevTop, Top, Bot);
			}
			PrevTop = Top;
			PrevBot = Bot;
		}
	}
}

void ABackdrop::BuildCity(FBackdropMesh& Solid, FBackdropMesh& Lights, FBackdropMesh& Glow)
{
	FRandomStream R(Seed);
	const float Bottom = -40000.f;
	const float ArcLen = FMath::DegreesToRadians(ArcDegrees) * Radius;
	float U = 0.f;
	// Two rows: far row of tall towers, near row of lower blocks in front.
	for (int32 Row = 0; Row < 2; ++Row)
	{
		U = 0.f;
		const float Dist = Radius * (Row == 0 ? 1.f : 0.93f);
		const float RowLen = ArcLen * (Row == 0 ? 1.f : 0.93f);
		while (U < RowLen)
		{
			const float W = R.FRandRange(1500.f, 5000.f);
			const float T0 = U / RowLen, T1 = FMath::Min(1.f, (U + W) / RowLen);
			const float Mid = 0.5f * (T0 + T1);
			// Downtown in the middle: taller there.
			const float Center = FMath::Exp(-FMath::Square((Mid - 0.5f) / 0.22f));
			float H = (Row == 0 ? 1.f : 0.45f) * MaxHeight * FMath::Clamp(R.FRandRange(0.08f, 0.35f) + Center * R.FRandRange(0.3f, 0.75f), 0.05f, 1.f);
			if (R.FRand() < 0.15f)
			{
				H *= 0.3f; // gap / low building
			}
			// Taper toward both ends so the skyline thins out into the mist instead of stopping dead.
			H *= FMath::Lerp(0.2f, 1.f, FMath::SmoothStep(0.f, 0.18f, FMath::Min(Mid, 1.f - Mid)));
			const FLinearColor Col = Row == 0 ? FarColor : NearColor;
			const int32 A = Solid.Add(OnArc(T0, Dist, Bottom), Col * 0.7f);
			const int32 B = Solid.Add(OnArc(T0, Dist, H), Col);
			const int32 C = Solid.Add(OnArc(T1, Dist, H), Col);
			const int32 D = Solid.Add(OnArc(T1, Dist, Bottom), Col * 0.7f);
			Solid.Quad(A, B, C, D);
			// Lit windows: small clusters on a floor grid, slightly in front of the face.
			const float FloorH = 1200.f, BayW = 1000.f;
			for (float Z = 600.f; Z < H - 600.f; Z += FloorH)
			{
				for (float Bx = U + 300.f; Bx < U + W - 700.f; Bx += BayW)
				{
					if (R.FRand() > LitWindows)
					{
						continue;
					}
					const float Wd = R.FRandRange(500.f, 900.f);
					const float S0 = Bx / RowLen, S1 = (Bx + Wd) / RowLen;
					const float Shade = R.FRandRange(0.35f, 1.f);
					FLinearColor Lc = (R.FRand() < 0.25f ? FLinearColor(0.6f, 0.75f, 1.f) : WindowColor) * Shade;
					Lc.A = 1.f;
					const float Dz = Dist - 200.f;
					const int32 a = Lights.Add(OnArc(S0, Dz, Z), Lc), b = Lights.Add(OnArc(S0, Dz, Z + 500.f), Lc);
					const int32 c = Lights.Add(OnArc(S1, Dz, Z + 500.f), Lc), d = Lights.Add(OnArc(S1, Dz, Z), Lc);
					Lights.Quad(a, b, c, d);
				}
			}
			// Red aircraft light on the tall ones.
			if (H > MaxHeight * 0.6f)
			{
				const FLinearColor Red(1.f, 0.05f, 0.03f, 1.f);
				const float Tm = Mid, Dz = Dist - 300.f, Hw = 350.f / RowLen;
				const int32 a = Lights.Add(OnArc(Tm - Hw, Dz, H), Red), b = Lights.Add(OnArc(Tm - Hw, Dz, H + 700.f), Red);
				const int32 c = Lights.Add(OnArc(Tm + Hw, Dz, H + 700.f), Red), d = Lights.Add(OnArc(Tm + Hw, Dz, H), Red);
				Lights.Quad(a, b, c, d);
			}
			U += W + (R.FRand() < 0.3f ? R.FRandRange(200.f, 2500.f) : 0.f);
		}
	}
	// Solid base under both rows, so the gaps between buildings below the horizon do not show the glow behind.
	{
		const int32 BaseSteps = 64;
		int32 PA = INDEX_NONE, PB = INDEX_NONE;
		for (int32 s = 0; s <= BaseSteps; ++s)
		{
			const float T = float(s) / BaseSteps;
			const int32 A = Solid.Add(OnArc(T, Radius * 0.93f - 100.f, Bottom), NearColor * 0.7f);
			const int32 B = Solid.Add(OnArc(T, Radius * 0.93f - 100.f, 0.f), NearColor);
			if (PA != INDEX_NONE)
			{
				Solid.Quad(PA, PB, B, A);
			}
			PA = A;
			PB = B;
		}
	}
	// Light pollution: a band of glow behind the skyline, brightest at the horizon over downtown, fading up and sideways.
	const int32 Steps = 64;
	const float GlowDist = Radius * 1.05f;
	const float GlowTop = MaxHeight * 3.f;
	int32 P0 = INDEX_NONE, P1 = INDEX_NONE, P2 = INDEX_NONE;
	for (int32 s = 0; s <= Steps; ++s)
	{
		const float T = -0.15f + 1.3f * float(s) / Steps;
		const float Side = FMath::Exp(-FMath::Square((T - 0.5f) / 0.35f));
		FLinearColor Low = GlowColor * Side, Mid = GlowColor * Side * 0.35f, High = FLinearColor::Black;
		Low.A = Mid.A = High.A = 1.f;
		const int32 a = Glow.Add(OnArc(T, GlowDist, -5000.f), Low);
		const int32 b = Glow.Add(OnArc(T, GlowDist, GlowTop * 0.3f), Mid);
		const int32 c = Glow.Add(OnArc(T, GlowDist, GlowTop), High);
		if (P0 != INDEX_NONE)
		{
			Glow.Quad(P0, P1, b, a);
			Glow.Quad(P1, P2, c, b);
		}
		P0 = a;
		P1 = b;
		P2 = c;
	}
}
