#include "RailTrack.h"

#include "Components/BoxComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "SuburbStreet.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FTrackMesh
	{
		TArray<FVector> V;
		TArray<int32> I;
		TArray<FVector> N;
		TArray<FVector2D> UV;

		// Quad with a fixed normal; winding chosen so the face points along Want (UE front face = clockwise seen from the front).
		void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Want)
		{
			const int32 Base = V.Num();
			V.Append({ A, B, C, D });
			for (int32 k = 0; k < 4; ++k)
			{
				N.Add(Want);
			}
			UV.Append({ FVector2D(A.X, A.Y) / 200.f, FVector2D(B.X, B.Y) / 200.f, FVector2D(C.X, C.Y) / 200.f, FVector2D(D.X, D.Y) / 200.f });
			const bool bFront = FVector::DotProduct(FVector::CrossProduct(B - A, C - A), Want) < 0.f;
			if (bFront)
			{
				I.Append({ Base, Base + 1, Base + 2, Base, Base + 2, Base + 3 });
			}
			else
			{
				I.Append({ Base, Base + 2, Base + 1, Base, Base + 3, Base + 2 });
			}
		}
	};

	UMaterialInterface* Colored(UObject* Outer, const FLinearColor& Color)
	{
		static const TCHAR* Path = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
		UMaterialInterface* Base = FindObject<UMaterialInterface>(nullptr, Path);
		if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, Path);
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Outer);
		M->SetVectorParameterValue(TEXT("Color"), Color);
		return M;
	}
}

ARailTrack::ARailTrack()
{
	PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BedAndRails"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->bUseAsyncCooking = true;

	Sleepers = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Sleepers"));
	Sleepers->SetupAttachment(Root);
	Sleepers->SetStaticMesh(Cube.Object);
	Sleepers->SetMobility(EComponentMobility::Static);
	Sleepers->SetCollisionProfileName(TEXT("NoCollision"));
	Sleepers->SetCastShadow(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
	Blocker->SetHiddenInGame(true);
	Blocker->SetCanEverAffectNavigation(true);
	Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
}

float ARailTrack::GroundAt(float LocalX) const
{
	const FVector W = GetActorTransform().TransformPosition(FVector(LocalX, 0.f, 0.f));
	float Z = GroundZ;
	ASuburbStreet::FindGroundZ(GetWorld(), W, Z);
	return Z - GetActorLocation().Z;
}

void ARailTrack::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Mesh->ClearAllMeshSections();
	Sleepers->ClearInstances();

	// The line is dead level (trains don't climb over every bump): rail tops sit just above the road where it
	// crosses, and an embankment carries them over low ground. Two tracks, TrackSpacing apart.
	TArray<float> Xs;
	for (float X = -HalfLength; X <= HalfLength + 1.f;)
	{
		Xs.Add(X);
		const float Far = FMath::Abs(X);
		X += Far < 8000.f ? 200.f : (Far < 30000.f ? 1000.f : 5000.f);
	}
	TArray<float> Gs;
	for (float X : Xs)
	{
		Gs.Add(GroundAt(X));
	}
	const float RoadLevel = GroundAt(RoadCrossingX);
	const float RailH = 16.f, RailHalfW = 4.f;
	const float RailTop = RoadLevel + 3.f + 40.f;   // on a low ballast embankment; the road humps up over it
	const float RailBase = RailTop - RailH;
	const float SleeperTop = RailBase, SleeperH = 15.f;
	const float BedTop = SleeperTop - SleeperH + 4.f;           // sleepers sit a little into the ballast
	const float HalfSpacing = TrackSpacing * 0.5f;
	const float BedHalfTop = HalfSpacing + 170.f;
	const float HalfGauge = Gauge * 0.5f + RailHalfW;            // rail center from track center
	auto InRoad = [&](float X) { return FMath::Abs(X - RoadCrossingX) < RoadCrossingHalfWidth; };

	FTrackMesh Bed, Rails, Planks;
	for (int32 i = 0; i + 1 < Xs.Num(); ++i)
	{
		const float X0 = Xs[i], X1 = Xs[i + 1];
		// Ballast top, flat; under the road it is hidden below the asphalt.
		Bed.Quad(FVector(X0, -BedHalfTop, BedTop), FVector(X1, -BedHalfTop, BedTop), FVector(X1, BedHalfTop, BedTop), FVector(X0, BedHalfTop, BedTop), FVector::UpVector);
		// Embankment sides down to the ground at a 1:1.5 slope (a cutting where the ground is higher just gets buried).
		const float D0 = FMath::Max(40.f, (BedTop - Gs[i]) * 1.5f), D1 = FMath::Max(40.f, (BedTop - Gs[i + 1]) * 1.5f);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Bed.Quad(FVector(X0, Side * BedHalfTop, BedTop), FVector(X1, Side * BedHalfTop, BedTop),
				FVector(X1, Side * (BedHalfTop + D1), FMath::Min(BedTop, Gs[i + 1]) - 15.f), FVector(X0, Side * (BedHalfTop + D0), FMath::Min(BedTop, Gs[i]) - 15.f),
				FVector(0, Side * 0.55f, 0.83f));
		}
		for (int32 Track = -1; Track <= 1; Track += 2)
		{
			const float Tc = Track * HalfSpacing;
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const float Yc = Tc + Side * HalfGauge;
				Rails.Quad(FVector(X0, Yc - RailHalfW, RailTop), FVector(X1, Yc - RailHalfW, RailTop), FVector(X1, Yc + RailHalfW, RailTop), FVector(X0, Yc + RailHalfW, RailTop), FVector::UpVector);
				Rails.Quad(FVector(X0, Yc + RailHalfW, RailBase), FVector(X1, Yc + RailHalfW, RailBase), FVector(X1, Yc + RailHalfW, RailTop), FVector(X0, Yc + RailHalfW, RailTop), FVector(0, 1, 0));
				Rails.Quad(FVector(X0, Yc - RailHalfW, RailBase), FVector(X1, Yc - RailHalfW, RailBase), FVector(X1, Yc - RailHalfW, RailTop), FVector(X0, Yc - RailHalfW, RailTop), FVector(0, -1, 0));
			}
		}
	}
	// Crossing panels on the road: one level deck across both tracks, flush with the rail tops, with gaps for the
	// wheel flanges, ramping down to the road on the outside.
	{
		const float A = RoadCrossingX - RoadCrossingHalfWidth, B = RoadCrossingX + RoadCrossingHalfWidth;
		const float P = RailTop - 0.5f, Gap = RailHalfW + 3.f;
		const float RampLength = 380.f;
		// Deck sides at the road edges.
		for (int32 End = 0; End < 2; ++End)
		{
			const float Xe = End == 0 ? A : B, Yd = HalfSpacing + HalfGauge + 70.f;
			Planks.Quad(FVector(Xe, -Yd, P), FVector(Xe, Yd, P), FVector(Xe, Yd, RoadLevel - 30.f), FVector(Xe, -Yd, RoadLevel - 30.f), FVector(End == 0 ? -1.f : 1.f, 0, 0));
		}
		TArray<float> Cuts;   // y edges of the deck pieces between flange gaps
		Cuts.Add(-(HalfSpacing + HalfGauge + 70.f));
		for (int32 Track = -1; Track <= 1; Track += 2)
		{
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const float Yc = Track * HalfSpacing + Side * HalfGauge;
				Cuts.Add(Yc - Gap);
				Cuts.Add(Yc + Gap);
			}
		}
		Cuts.Add(HalfSpacing + HalfGauge + 70.f);
		Cuts.Sort();
		for (int32 k = 0; k + 1 < Cuts.Num(); k += 2)
		{
			Planks.Quad(FVector(A, Cuts[k], P), FVector(B, Cuts[k], P), FVector(B, Cuts[k + 1], P), FVector(A, Cuts[k + 1], P), FVector::UpVector);
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			// Asphalt ramp from the deck down to the road, and side skirts so it reads as a solid hump.
			const float Y0 = Side * (HalfSpacing + HalfGauge + 70.f), Y1 = Side * (HalfSpacing + HalfGauge + 70.f + RampLength);
			Planks.Quad(FVector(A, Y0, P), FVector(B, Y0, P), FVector(B, Y1, RoadLevel + 3.3f), FVector(A, Y1, RoadLevel + 3.3f), FVector(0, Side * 0.13f, 0.99f));
			for (int32 End = 0; End < 2; ++End)
			{
				const float Xe = End == 0 ? A : B;
				Planks.Quad(FVector(Xe, Y0, P), FVector(Xe, Y1, RoadLevel + 3.3f), FVector(Xe, Y1, RoadLevel - 30.f), FVector(Xe, Y0, RoadLevel - 30.f), FVector(End == 0 ? -1.f : 1.f, 0, 0));
			}
		}
	}
	Mesh->CreateMeshSection(0, Bed.V, Bed.I, Bed.N, Bed.UV, TArray<FColor>(), TArray<FProcMeshTangent>(), true);
	Mesh->CreateMeshSection(1, Rails.V, Rails.I, Rails.N, Rails.UV, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	Mesh->CreateMeshSection(2, Planks.V, Planks.I, Planks.N, Planks.UV, TArray<FColor>(), TArray<FProcMeshTangent>(), true);
	Mesh->SetMaterial(0, Colored(this, FLinearColor(0.16f, 0.15f, 0.14f)));
	Mesh->SetMaterial(1, Colored(this, FLinearColor(0.32f, 0.3f, 0.28f)));
	Mesh->SetMaterial(2, Colored(this, FLinearColor(0.09f, 0.08f, 0.07f)));

	// Sleepers (cube is 100 cm): 260 x 24 x 15 cm under each track, only near the town.
	TArray<FTransform> Xf;
	const float SleeperReach = FMath::Min(HalfLength, 12000.f);
	for (float X = -SleeperReach; X <= SleeperReach; X += SleeperSpacing)
	{
		if (InRoad(X) || FMath::Abs(X - RoadCrossingX) < RoadCrossingHalfWidth + 10.f)
		{
			continue;
		}
		for (int32 Track = -1; Track <= 1; Track += 2)
		{
			Xf.Add(FTransform(FRotator::ZeroRotator, FVector(X, Track * HalfSpacing, SleeperTop - SleeperH * 0.5f), FVector(0.24f, 2.6f, SleeperH / 100.f)));
		}
	}
	Sleepers->AddInstances(Xf, false);
	Sleepers->SetMaterial(0, Colored(this, FLinearColor(0.07f, 0.05f, 0.035f)));
	Sleepers->SetCullDistances(FMath::RoundToInt(SleeperCullDistance * 0.8f), FMath::RoundToInt(SleeperCullDistance));

	if (BlockerHeight > 0.f)
	{
		Blocker->SetBoxExtent(FVector(HalfLength, TrackSpacing * 0.5f + 260.f, BlockerHeight * 0.5f));
		Blocker->SetRelativeLocation(FVector(0.f, 0.f, RoadLevel + BlockerHeight * 0.5f - 100.f));
		Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	else
	{
		Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
