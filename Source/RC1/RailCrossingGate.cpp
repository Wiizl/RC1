#include "RailCrossingGate.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* LoadMat(const TCHAR* Path)
	{
		UMaterialInterface* M = FindObject<UMaterialInterface>(nullptr, Path);
		return M ? M : LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	const TCHAR* BasePath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const TCHAR* LensPath = TEXT("/Game/Suburb/Materials/M_SignalLens.M_SignalLens");
}

ARailCrossingGate::ARailCrossingGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
	auto Part = [&](const TCHAR* Name, UStaticMesh* M, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bCollide)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Root);
		C->SetStaticMesh(M);
		C->SetMobility(EComponentMobility::Static);
		C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		C->SetRelativeLocationAndRotation(Loc, Rot);
		C->SetRelativeScale3D(Scale);
		return C;
	};
	Post = Part(TEXT("Post"), Cyl.Object, FVector(0, 0, 200), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 4.f), true);
	// Crossbuck: two white boards in an X near the top, facing +X.
	CrossA = Part(TEXT("CrossA"), Cube.Object, FVector(9, 0, 360), FRotator(0, 0, 45), FVector(0.03f, 1.2f, 0.22f), false);
	CrossB = Part(TEXT("CrossB"), Cube.Object, FVector(10, 0, 360), FRotator(0, 0, -45), FVector(0.03f, 1.2f, 0.22f), false);
	// Light bar with two lamps facing +X.
	LightBar = Part(TEXT("LightBar"), Cube.Object, FVector(8, 0, 270), FRotator::ZeroRotator, FVector(0.06f, 0.9f, 0.08f), false);
	LampL = Part(TEXT("LampL"), Cyl.Object, FVector(14, -38, 270), FRotator(90, 0, 0), FVector(0.26f, 0.26f, 0.06f), false);
	LampR = Part(TEXT("LampR"), Cyl.Object, FVector(14, 38, 270), FRotator(90, 0, 0), FVector(0.26f, 0.26f, 0.06f), false);
	LampL->SetMobility(EComponentMobility::Movable);
	LampR->SetMobility(EComponentMobility::Movable);
	// Gate mechanism box beside the post; the arm pivots from it, lowered along +Y.
	GateBox = Part(TEXT("GateBox"), Cube.Object, FVector(-25, 0, 80), FRotator::ZeroRotator, FVector(0.35f, 0.3f, 0.9f), true);
	Arm = Part(TEXT("Arm"), Cube.Object, FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, true);

	Glare = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glare"));
	Glare->SetupAttachment(Root);
	Glare->SetMobility(EComponentMobility::Movable);
	Glare->SetCastShadows(false);
	Glare->SetIntensityUnits(ELightUnits::Candelas);
	Glare->SetLightColor(FLinearColor(1.f, 0.08f, 0.04f));
	Glare->SetAttenuationRadius(800.f);
	Glare->SetRelativeLocation(FVector(60, 0, 270));

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
	Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Blocker->SetHiddenInGame(true);
}

void ARailCrossingGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UMaterialInterface* Base = LoadMat(BasePath);
	auto Paint = [&](UStaticMeshComponent* C, const FLinearColor& Col)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		M->SetVectorParameterValue(TEXT("Color"), Col);
		C->SetMaterial(0, M);
	};
	Paint(Post, FLinearColor(0.6f, 0.6f, 0.58f));
	Paint(CrossA, FLinearColor(0.8f, 0.8f, 0.78f));
	Paint(CrossB, FLinearColor(0.8f, 0.8f, 0.78f));
	Paint(LightBar, FLinearColor(0.02f, 0.02f, 0.02f));
	Paint(GateBox, FLinearColor(0.55f, 0.55f, 0.52f));

	// Arm: hidden base piece plus red/white stripes as extra parts.
	Arm->SetRelativeLocation(FVector(-25.f, ArmLength * 0.5f, ArmHeight));
	Arm->SetRelativeScale3D(FVector(0.12f, ArmLength / 100.f, 0.12f));
	Paint(Arm, FLinearColor(0.75f, 0.75f, 0.72f));
	for (UStaticMeshComponent* S : Stripes)
	{
		if (S) S->DestroyComponent();
	}
	Stripes.Reset();
	const int32 N = FMath::Max(2, FMath::RoundToInt(ArmLength / 60.f));
	for (int32 k = 0; k < N; k += 2)
	{
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
		S->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		S->SetStaticMesh(Arm->GetStaticMesh());
		S->SetMobility(EComponentMobility::Static);
		S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		S->SetupAttachment(Root);
		const float Seg = ArmLength / N;
		S->SetRelativeLocation(FVector(-25.f, Seg * (k + 0.5f), ArmHeight));
		S->SetRelativeScale3D(FVector(0.125f, Seg / 100.f, 0.125f));
		S->RegisterComponent();
		Paint(S, FLinearColor(0.6f, 0.02f, 0.02f));
		Stripes.Add(S);
	}
	// Under-arm blocker: arm height down to the road, full arm length.
	Blocker->SetBoxExtent(FVector(30.f, ArmLength * 0.5f, (ArmHeight + 20.f) * 0.5f));
	Blocker->SetRelativeLocation(FVector(-25.f, ArmLength * 0.5f, (ArmHeight + 20.f) * 0.5f));

	UMaterialInterface* Lens = LoadMat(LensPath);
	auto LensMid = [&](UStaticMeshComponent* C)
	{
		if (!Lens)
		{
			Paint(C, FLinearColor(0.5f, 0.02f, 0.02f));
			return (UMaterialInstanceDynamic*)nullptr;
		}
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Lens, this);
		M->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.04f, 0.02f));
		M->SetScalarParameterValue(TEXT("Glow"), 0.f);
		C->SetMaterial(0, M);
		return M;
	};
	MidL = LensMid(LampL);
	MidR = LensMid(LampR);
	// Editor view: left lamp lit (play mode flashes them in turn).
	if (MidL) MidL->SetScalarParameterValue(TEXT("Glow"), Glow);
	Glare->SetIntensity(LightIntensity);
	Glare->SetRelativeLocation(FVector(60.f, -38.f, 270.f));
	Lit = -1;
}

void ARailCrossingGate::BeginPlay()
{
	Super::BeginPlay();
	if (!MidL)
	{
		OnConstruction(GetActorTransform());
	}
}

void ARailCrossingGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock = FMath::Fmod(Clock + DeltaSeconds, FMath::Max(0.1f, FlashPeriod));
	const int32 Now = Clock < FlashPeriod * 0.5f ? 0 : 1;
	if (Now == Lit)
	{
		return;
	}
	Lit = Now;
	if (MidL) MidL->SetScalarParameterValue(TEXT("Glow"), Now == 0 ? Glow : 0.f);
	if (MidR) MidR->SetScalarParameterValue(TEXT("Glow"), Now == 1 ? Glow : 0.f);
	Glare->SetIntensity(LightIntensity);
	Glare->SetRelativeLocation(FVector(60.f, Now == 0 ? -38.f : 38.f, 270.f));
}
