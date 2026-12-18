#include "BlockoutActor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABlockoutActor::ABlockoutActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RampFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_Ramp.SM_Ramp"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylFinder.Object;
	SphereMesh = SphereFinder.Object;
	ConeMesh = ConeFinder.Object;
	RampMesh = RampFinder.Object;
	BaseMaterial = MatFinder.Object;
}

void ABlockoutActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MaterialCache.Reset();
	ActiveTags.Reset();
	ActiveParent = nullptr;
	GlassMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Suburb/Materials/M_Glass.M_Glass"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	BuildParts();
	ActiveTags.Reset();
	ActiveParent = nullptr;
	BatchParts();
}

void ABlockoutActor::BatchParts()
{
	struct FGroup
	{
		UStaticMesh* Mesh = nullptr;
		TArray<UMaterialInterface*> Mats;
		bool bCollide = false;
		bool bShadow = true;
		TArray<FTransform> Xforms;
	};
	TArray<FGroup> Groups;
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (!Part || Part->IsA<UInstancedStaticMeshComponent>() || Part->CreationMethod != EComponentCreationMethod::UserConstructionScript
			|| Part->GetAttachParent() != Root || Part->Mobility != EComponentMobility::Static || !Part->IsVisible()
			|| Part->ComponentTags.Num() > 0 || !Part->GetStaticMesh())
		{
			continue;
		}
		const bool bCollide = Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		TArray<UMaterialInterface*> Mats;
		for (int32 i = 0; i < Part->GetNumMaterials(); ++i)
		{
			Mats.Add(Part->GetMaterial(i));
		}
		FGroup* G = Groups.FindByPredicate([&](const FGroup& X)
		{
			return X.Mesh == Part->GetStaticMesh() && X.Mats == Mats && X.bCollide == bCollide && X.bShadow == Part->CastShadow;
		});
		if (!G)
		{
			G = &Groups.AddDefaulted_GetRef();
			G->Mesh = Part->GetStaticMesh();
			G->Mats = Mats;
			G->bCollide = bCollide;
			G->bShadow = Part->CastShadow;
		}
		G->Xforms.Add(Part->GetRelativeTransform());
		Part->DestroyComponent();
	}
	for (const FGroup& G : Groups)
	{
		UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transactional);
		Ism->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Ism->SetMobility(EComponentMobility::Static);
		Ism->SetupAttachment(Root);
		Ism->SetStaticMesh(G.Mesh);
		for (int32 i = 0; i < G.Mats.Num(); ++i)
		{
			Ism->SetMaterial(i, G.Mats[i]);
		}
		Ism->SetCastShadow(G.bShadow);
		if (G.bCollide)
		{
			Ism->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		}
		else
		{
			Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		Ism->SetGenerateOverlapEvents(false);
		Ism->RegisterComponent();
		Ism->AddInstances(G.Xforms, false, false, false);
	}
}

void ABlockoutActor::BeginPlay()
{
#if !WITH_EDITOR
	// In a packaged build the generated parts of placed actors are not loaded with the level (they come from the
	// construction script, which only runs in the editor or on spawn). Rebuild them before play starts.
	TArray<UActorComponent*> Old;
	GetComponents(Old);
	for (UActorComponent* Comp : Old)
	{
		if (Comp && Comp->CreationMethod == EComponentCreationMethod::UserConstructionScript)
		{
			Comp->DestroyComponent();
		}
	}
	OnConstruction(GetActorTransform());
#endif
	Super::BeginPlay();
}

UMaterialInterface* ABlockoutActor::GetColorMaterial(const FLinearColor& Color)
{
	const uint32 Key = Color.ToFColor(false).ToPackedARGB();
	if (TObjectPtr<UMaterialInstanceDynamic>* Found = MaterialCache.Find(Key))
	{
		return *Found;
	}
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Mid->SetVectorParameterValue(TEXT("Color"), Color);
	MaterialCache.Add(Key, Mid);
	return Mid;
}

UMaterialInterface* ABlockoutActor::GetGlassMaterial()
{
	return GlassMaterial ? GlassMaterial.Get() : GetColorMaterial(FLinearColor(0.35f, 0.5f, 0.6f));
}

UStaticMeshComponent* ABlockoutActor::AddPart(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color,
	const FRotator& Rotation, bool bCollide, bool bShadow)
{
	USceneComponent* Parent = ActiveParent ? ActiveParent.Get() : Root.Get();
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
	Part->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Part->SetMobility(Parent == Root ? EComponentMobility::Static : EComponentMobility::Movable);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocationAndRotation(Center, Rotation);
	Part->SetRelativeScale3D(Size / 100.f);
	Part->SetMaterial(0, GetColorMaterial(Color));
	Part->SetCastShadow(bShadow);
	if (bCollide)
	{
		Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Part->SetGenerateOverlapEvents(false);
	Part->ComponentTags.Append(ActiveTags);
	Part->RegisterComponent();
	return Part;
}

UStaticMeshComponent* ABlockoutActor::Box(const FVector& Bottom, const FVector& Size, const FLinearColor& Color, bool bCollide, bool bShadow, float Yaw)
{
	return AddPart(CubeMesh, Bottom + FVector(0, 0, Size.Z * 0.5f), Size, Color, FRotator(0, Yaw, 0), bCollide, bShadow);
}

UStaticMeshComponent* ABlockoutActor::BoxMinMax(const FVector& Min, const FVector& Max, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	const FVector Size = (Max - Min).GetAbs();
	if (Size.X < 0.5f || Size.Y < 0.5f || Size.Z < 0.5f)
	{
		return nullptr;
	}
	return AddPart(CubeMesh, (Min + Max) * 0.5f, Size, Color, FRotator::ZeroRotator, bCollide, bShadow);
}

UStaticMeshComponent* ABlockoutActor::Cyl(const FVector& Bottom, float Diameter, float Height, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	return AddPart(CylinderMesh, Bottom + FVector(0, 0, Height * 0.5f), FVector(Diameter, Diameter, Height), Color, FRotator::ZeroRotator, bCollide, bShadow);
}

UStaticMeshComponent* ABlockoutActor::Ball(const FVector& Center, const FVector& Size, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	return AddPart(SphereMesh, Center, Size, Color, FRotator::ZeroRotator, bCollide, bShadow);
}

UStaticMeshComponent* ABlockoutActor::Cone(const FVector& Bottom, float Diameter, float Height, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	return AddPart(ConeMesh, Bottom + FVector(0, 0, Height * 0.5f), FVector(Diameter, Diameter, Height), Color, FRotator::ZeroRotator, bCollide, bShadow);
}

UStaticMeshComponent* ABlockoutActor::Ramp(const FVector& Corner, const FVector& Size, const FLinearColor& Color, float Yaw, bool bCollide)
{
	return AddPart(RampMesh, Corner, Size, Color, FRotator(0, Yaw, 0), bCollide, true);
}

UStaticMeshComponent* ABlockoutActor::YawBox(const FVector& Origin, float Yaw, const FVector& Local, const FVector& Size, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	return Box(Origin + FRotator(0, Yaw, 0).RotateVector(Local), Size, Color, bCollide, bShadow, Yaw);
}

void ABlockoutActor::Car(const FVector& Bottom, float Yaw, const FLinearColor& Color)
{
	const FLinearColor Tire(0.04f, 0.04f, 0.045f);
	const FLinearColor Window(0.08f, 0.1f, 0.13f);
	const FLinearColor Chrome(0.6f, 0.62f, 0.65f);
	YawBox(Bottom, Yaw, FVector(0, 0, 30.f), FVector(440.f, 180.f, 65.f), Color, true, true);
	YawBox(Bottom, Yaw, FVector(-20.f, 0, 95.f), FVector(240.f, 164.f, 55.f), Color, true, true);
	YawBox(Bottom, Yaw, FVector(-20.f, 0, 100.f), FVector(244.f, 166.f, 42.f), Window, false, false);
	YawBox(Bottom, Yaw, FVector(222.f, 0, 50.f), FVector(6.f, 170.f, 20.f), Chrome, false, false);
	YawBox(Bottom, Yaw, FVector(-222.f, 0, 50.f), FVector(6.f, 170.f, 20.f), FLinearColor(0.5f, 0.05f, 0.05f), false, false);
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			const FVector P = Bottom + FRotator(0, Yaw, 0).RotateVector(FVector(SX * 140.f, SY * 82.f, 34.f));
			AddPart(CylinderMesh, P, FVector(68.f, 68.f, 24.f), Tire, FRotator(0.f, Yaw, 90.f), false, false);
		}
	}
}

void ABlockoutActor::TrashCan(const FVector& Bottom, const FLinearColor& Color)
{
	Cyl(Bottom, 62.f, 88.f, Color, true, true);
	Cyl(Bottom + FVector(0, 0, 88.f), 68.f, 6.f, Color * 0.7f, true, false);
	Box(Bottom + FVector(0, 0, 94.f), FVector(20.f, 6.f, 5.f), Color * 0.5f, false, false);
}

UStaticMeshComponent* ABlockoutActor::MeshPart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollide, bool bShadow)
{
	if (!Mesh)
	{
		return nullptr;
	}
	USceneComponent* Parent = ActiveParent ? ActiveParent.Get() : Root.Get();
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
	Part->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Part->SetMobility(Parent == Root ? EComponentMobility::Static : EComponentMobility::Movable);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeTransform(FTransform(Rotation, Location, Scale));
	Part->SetCastShadow(bShadow);
	if (bCollide)
	{
		Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Part->SetGenerateOverlapEvents(false);
	Part->ComponentTags.Append(ActiveTags);
	Part->RegisterComponent();
	return Part;
}
