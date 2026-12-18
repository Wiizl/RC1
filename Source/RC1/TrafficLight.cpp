#include "TrafficLight.h"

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

	const TCHAR* LensPath = TEXT("/Game/Suburb/Materials/M_SignalLens.M_SignalLens");
	const TCHAR* BasePath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
}

ATrafficLight::ATrafficLight()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;

	auto Part = [&](const TCHAR* Name, UStaticMesh* M, bool bCollide)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Root);
		C->SetStaticMesh(M);
		C->SetMobility(EComponentMobility::Static);
		C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
		return C;
	};
	Pole = Part(TEXT("Pole"), Cyl.Object, true);
	Arm = Part(TEXT("Arm"), Cyl.Object, false);
	Head = Part(TEXT("Head"), Cube.Object, false);
	Backplate = Part(TEXT("Backplate"), Cube.Object, false);
	RedLens = Part(TEXT("RedLens"), Cyl.Object, false);
	YellowLens = Part(TEXT("YellowLens"), Cyl.Object, false);
	GreenLens = Part(TEXT("GreenLens"), Cyl.Object, false);
	for (UStaticMeshComponent* L : { RedLens.Get(), YellowLens.Get(), GreenLens.Get() })
	{
		L->SetCastShadow(false);
		L->SetMobility(EComponentMobility::Movable);
	}

	YellowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("YellowLight"));
	YellowLight->SetupAttachment(Root);
	YellowLight->SetMobility(EComponentMobility::Movable);
	YellowLight->SetCastShadows(false);
	YellowLight->SetIntensityUnits(ELightUnits::Candelas);
	YellowLight->SetLightColor(FLinearColor(1.f, 0.62f, 0.12f));
	YellowLight->SetAttenuationRadius(700.f);
}

void ATrafficLight::Layout()
{
	const float Top = PoleHeight;
	// Pole: cylinder is 100 x 100 x 100, centred.
	Pole->SetRelativeLocationAndRotation(FVector(0, 0, Top * 0.5f), FRotator::ZeroRotator);
	Pole->SetRelativeScale3D(FVector(0.18f, 0.18f, Top / 100.f));
	// Arm along +Y near the top.
	Arm->SetRelativeLocationAndRotation(FVector(0, ArmLength * 0.5f, Top - 30.f), FRotator(0.f, 0.f, 90.f));
	Arm->SetRelativeScale3D(FVector(0.12f, 0.12f, ArmLength / 100.f));
	// Head hangs at the arm's end, lenses facing +X.
	const FVector HeadC(0.f, ArmLength - 20.f, Top - 30.f - 75.f);
	Head->SetRelativeLocationAndRotation(HeadC, FRotator::ZeroRotator);
	Head->SetRelativeScale3D(FVector(0.32f, 0.36f, 1.05f));
	Backplate->SetRelativeLocationAndRotation(HeadC - FVector(14.f, 0, 0), FRotator::ZeroRotator);
	Backplate->SetRelativeScale3D(FVector(0.03f, 0.6f, 1.3f));
	const float Gap = 32.f;
	int32 i = 0;
	for (UStaticMeshComponent* L : { RedLens.Get(), YellowLens.Get(), GreenLens.Get() })
	{
		L->SetRelativeLocationAndRotation(HeadC + FVector(16.5f, 0.f, Gap - i * Gap), FRotator(90.f, 0.f, 0.f));
		L->SetRelativeScale3D(FVector(0.24f, 0.24f, 0.02f));
		++i;
	}
	YellowLight->SetRelativeLocation(HeadC + FVector(45.f, 0.f, 0.f));
}

void ATrafficLight::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Layout();
	UMaterialInterface* Base = LoadMat(BasePath);
	UMaterialInterface* Lens = LoadMat(LensPath);
	auto Painted = [&](UStaticMeshComponent* C, const FLinearColor& Col)
	{
		if (Base)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
			M->SetVectorParameterValue(TEXT("Color"), Col);
			C->SetMaterial(0, M);
		}
	};
	Painted(Pole, FLinearColor(0.12f, 0.12f, 0.11f));
	Painted(Arm, FLinearColor(0.12f, 0.12f, 0.11f));
	Painted(Head, FLinearColor(0.35f, 0.27f, 0.03f));
	Painted(Backplate, FLinearColor(0.02f, 0.02f, 0.02f));
	auto Lit = [&](UStaticMeshComponent* C, const FLinearColor& Col, float Strength)
	{
		if (!Lens)
		{
			Painted(C, Col);
			return (UMaterialInstanceDynamic*)nullptr;
		}
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Lens, this);
		M->SetVectorParameterValue(TEXT("Color"), Col);
		M->SetScalarParameterValue(TEXT("Glow"), Strength);
		C->SetMaterial(0, M);
		return M;
	};
	Lit(RedLens, FLinearColor(1.f, 0.05f, 0.03f), 0.f);
	Lit(GreenLens, FLinearColor(0.1f, 1.f, 0.45f), 0.f);
	YellowMid = Lit(YellowLens, FLinearColor(1.f, 0.6f, 0.05f), Glow);
	YellowLight->SetIntensity(LightIntensity);
	YellowLight->SetVisibility(LightIntensity > 0.f);
}

void ATrafficLight::BeginPlay()
{
	Super::BeginPlay();
	if (!YellowMid)
	{
		OnConstruction(GetActorTransform());
	}
	Clock = BlinkPhase * BlinkPeriod;
}

void ATrafficLight::SetYellow(bool bOn)
{
	if (bOn == bYellowOn)
	{
		return;
	}
	bYellowOn = bOn;
	if (YellowMid)
	{
		YellowMid->SetScalarParameterValue(TEXT("Glow"), bOn ? Glow : 0.f);
	}
	YellowLight->SetIntensity(bOn ? LightIntensity : 0.f);
}

void ATrafficLight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock = FMath::Fmod(Clock + DeltaSeconds, FMath::Max(0.1f, BlinkPeriod));
	SetYellow(Clock < BlinkPeriod * 0.5f);
}
