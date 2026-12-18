#include "GrassField.h"
#include "BoxKit.h"
#include "EngineUtils.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ProceduralMeshComponent.h"
#include "SuburbStreet.h"

namespace
{
	/** Street mesh section that is the lawn/terrain (see ASuburbStreet). */
	constexpr int32 GrassSection = 4;
}

AGrassField::AGrassField()
{
	PrimaryActorTick.bCanEverTick = false;
	Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Grass"));
	Instances->SetMobility(EComponentMobility::Static);
	Instances->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Instances->SetCastShadow(false);
	Instances->bAffectDistanceFieldLighting = false;
	Instances->bAffectDynamicIndirectLighting = false;
	Instances->SetGenerateOverlapEvents(false);
	Instances->bDisableCollision = true;
	RootComponent = Instances;
}

void AGrassField::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	bRebuild = false;
	Instances->ClearInstances();
	Instances->SetStaticMesh(Mesh);
	Instances->SetCullDistances(FMath::RoundToInt(CullDistance * 0.75f), FMath::RoundToInt(CullDistance));
	InstanceCount = 0;
	UWorld* World = GetWorld();
	ASuburbStreet* Street = nullptr;
	if (World)
	{
		for (TActorIterator<ASuburbStreet> It(World); It; ++It)
		{
			Street = *It;
			break;
		}
	}
	if (!Mesh || !Street || !Street->Mesh)
	{
		return;
	}

	// Height per lot.
	FRandomStream HR(Seed);
	TArray<float> Heights;
	for (int32 i = 0; i < Street->Lots.Num(); ++i)
	{
		const float Pick = HR.FRand();
		const float Random = Pick < 0.35f ? HR.FRandRange(0.45f, 0.65f) : (Pick < 0.75f ? HR.FRandRange(0.85f, 1.1f) : HR.FRandRange(1.5f, 2.1f));
		Heights.Add(LotHeights.IsValidIndex(i) && LotHeights[i] > 0.f ? LotHeights[i] : Random);
	}

	const float Length = Street->StreetLength();
	const float Inner = Street->SidewalkOuter + 5.f;
	const float Spacing = 100.f / FMath::Sqrt(Density); // cm between clumps on a jittered grid
	FRandomStream R(Seed * 7919 + 1);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrassField), true);
	Params.bReturnFaceIndex = true;
	Params.AddIgnoredActor(this);
	const FTransform Inv = Transform.Inverse();
	TArray<FTransform> Xforms;
	Xforms.Reserve(200000);
	// Footprints of BoxKit sites (shops, lots): read from their data, so it works whatever order actors load in.
	struct FKeepOut { FTransform Kit; FVector2D Min, Max; };
	TArray<FKeepOut> KeepOut;
	for (TActorIterator<ABoxKit> It(World); It; ++It)
	{
		for (const FKitBox& B : It->Boxes)
		{
			if (B.Size.X * B.Size.Y < 40000.f) continue;   // only slabs/buildings bigger than 2x2 m
			const float Pad = EdgeClearance + 10.f;
			const FVector2D C(B.Center.X, B.Center.Y);
			// Rotated boxes (ramps) are small; treat every box as axis-aligned in kit space.
			KeepOut.Add({ It->GetActorTransform(), C - FVector2D(B.Size.X, B.Size.Y) * 0.5f - Pad, C + FVector2D(B.Size.X, B.Size.Y) * 0.5f + Pad });
		}
	}
	auto InKeepOut = [&](const FVector& P)
	{
		for (const FKeepOut& K : KeepOut)
		{
			const FVector L = K.Kit.InverseTransformPosition(P);
			if (L.X >= K.Min.X && L.X <= K.Max.X && L.Y >= K.Min.Y && L.Y <= K.Max.Y) return true;
		}
		return false;
	};

	for (float S = Spacing * 0.5f; S < Length; S += Spacing)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			for (float D = Inner; D < MaxDistanceFromRoad; D += Spacing)
			{
				const float Sj = S + R.FRandRange(-0.5f, 0.5f) * Spacing;
				const float Dj = D + R.FRandRange(-0.5f, 0.5f) * Spacing;
				if (Dj < Inner)
				{
					continue;
				}
				// Lot this point belongs to; skip the strip where its stairs climb from the sidewalk to the yard
				// (the lawn surface runs under the steps and would poke grass through them).
				float H = DefaultHeight;
				bool bOnStairs = false;
				for (int32 i = 0; i < Street->Lots.Num(); ++i)
				{
					const FStreetLot& Lot = Street->Lots[i];
					if (Lot.Side == Side && Sj >= Lot.SStart && Sj <= Lot.SEnd)
					{
						H = Heights[i];
						bOnStairs = Street->LotWallD(i) > 0.f && FMath::Abs(Sj - Lot.WalkS) < Lot.StairWidth * 0.5f + EdgeClearance + 25.f
							&& Dj < Street->LotYardD(i) + EdgeClearance + 25.f;
						break;
					}
				}
				if (bOnStairs)
				{
					continue;
				}
				const FVector P2 = Street->StreetPoint(Sj, Dj * Side);
				if (InKeepOut(P2))
				{
					continue;
				}
				const float GroundZ = Street->GetGroundZ(P2);
				// First thing hit from above must be the street's lawn.
				FHitResult Hit;
				const FVector Top(P2.X, P2.Y, GroundZ + 2000.f), Bottom(P2.X, P2.Y, GroundZ - 200.f);
				if (!World->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Visibility, Params))
				{
					continue;
				}
				if (Hit.GetComponent() != Street->Mesh)
				{
					continue;
				}
				int32 Section = INDEX_NONE;
				Street->Mesh->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section);
				if (Section != GrassSection)
				{
					continue;
				}
				// A clump is ~50 cm wide: the ground all around it must be lawn at about the same height,
				// so no blades hang over wall edges, stairs, walks or kerbs.
				bool bClear = true;
				for (int32 k = 0; k < 6 && bClear; ++k)
				{
					const float A = k * PI / 3.f;
					const FVector O(FMath::Cos(A) * EdgeClearance, FMath::Sin(A) * EdgeClearance, 0.f);
					FHitResult H2;
					if (!World->LineTraceSingleByChannel(H2, Top + O, Bottom + O, ECC_Visibility, Params) || H2.GetComponent() != Street->Mesh
						|| FMath::Abs(H2.ImpactPoint.Z - Hit.ImpactPoint.Z) > 25.f)
					{
						bClear = false;
						break;
					}
					int32 S2 = INDEX_NONE;
					Street->Mesh->GetMaterialFromCollisionFaceIndex(H2.FaceIndex, S2);
					bClear = S2 == GrassSection;
				}
				if (!bClear)
				{
					continue;
				}
				const float Sc = R.FRandRange(0.8f, 1.25f);
				const FVector Local = Inv.TransformPosition(FVector(P2.X, P2.Y, Hit.ImpactPoint.Z - 1.f));
				Xforms.Add(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), Local, FVector(Sc, Sc, Sc * H * R.FRandRange(0.8f, 1.2f))));
			}
		}
	}
	Instances->AddInstances(Xforms, false);
	InstanceCount = Xforms.Num();
}
