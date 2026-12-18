#include "MeshScatter.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "SuburbStreet.h"

AMeshScatter::AMeshScatter()
{
	PrimaryActorTick.bCanEverTick = false;
	Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
	Instances->SetMobility(EComponentMobility::Static);
	RootComponent = Instances;
}

void AMeshScatter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Instances->ClearInstances();
	Instances->SetStaticMesh(Mesh);
	Instances->SetCollisionProfileName(bCollide ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Instances->SetCullDistances(0, 25000);
	if (!Mesh)
	{
		return;
	}
	FRandomStream R(Seed);
	TArray<FTransform> Xforms;
	for (int32 i = 0; i < Count; ++i)
	{
		FVector P;
		if (Size.Y <= 1.f)
		{
			const float T = Count > 1 ? float(i) / (Count - 1) : 0.5f;
			P = FVector((T - 0.5f) * Size.X + R.FRandRange(-15.f, 15.f), R.FRandRange(-15.f, 15.f), 0.f);
		}
		else
		{
			P = FVector(R.FRandRange(-0.5f, 0.5f) * Size.X, R.FRandRange(-0.5f, 0.5f) * Size.Y, 0.f);
		}
		P.Z = -SinkDepth;
		// Sit each plant on the generated street ground (hills, lowered lots), if there is one.
		float GroundZ;
		const FVector WorldP = Transform.TransformPosition(FVector(P.X, P.Y, 0.f));
		if (ASuburbStreet::FindGroundZ(GetWorld(), WorldP, GroundZ))
		{
			P.Z = Transform.InverseTransformPosition(FVector(WorldP.X, WorldP.Y, GroundZ)).Z - SinkDepth;
		}
		const float S = R.FRandRange(ScaleRange.X, ScaleRange.Y);
		Xforms.Add(FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), P, FVector(S, S, S * R.FRandRange(0.9f, 1.1f))));
	}
	Instances->AddInstances(Xforms, false);
}
