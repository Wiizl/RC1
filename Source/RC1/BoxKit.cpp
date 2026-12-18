#include "BoxKit.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UStaticMesh* KitMesh(int32 Shape)
	{
		const TCHAR* Path = Shape == 1 ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
			: Shape == 2 ? TEXT("/Engine/BasicShapes/Cone.Cone")
			: Shape == 3 ? TEXT("/Engine/BasicShapes/Sphere.Sphere")
			: TEXT("/Engine/BasicShapes/Cube.Cube");
		UStaticMesh* M = FindObject<UStaticMesh>(nullptr, Path);
		return M ? M : LoadObject<UStaticMesh>(nullptr, Path);
	}
}

ABoxKit::ABoxKit()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
}

void ABoxKit::SetContents(const TArray<FKitBox>& InBoxes, const TArray<FKitLight>& InLights, const TArray<FKitText>& InTexts)
{
	Modify();
	Boxes = InBoxes;
	Lights = InLights;
	Texts = InTexts;
	Rebuild();
}

void ABoxKit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void ABoxKit::Rebuild()
{
	for (UActorComponent* C : Built)
	{
		if (C) C->DestroyComponent();
	}
	Built.Reset();
	auto Make = [&](auto* C)
	{
		C->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		C->SetupAttachment(Root);
		C->RegisterComponent();
		Built.Add(C);
		return C;
	};

	// One instanced mesh per (material, shape).
	TMap<int32, UInstancedStaticMeshComponent*> Ism;
	for (const FKitBox& B : Boxes)
	{
		const int32 Key = B.Material * 4 + FMath::Clamp(B.Shape, 0, 3);
		UInstancedStaticMeshComponent*& C = Ism.FindOrAdd(Key);
		if (!C)
		{
			C = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transactional);
			C->SetStaticMesh(KitMesh(B.Shape));
			C->SetMobility(EComponentMobility::Static);
			const bool bCollide = !MaterialCollides.IsValidIndex(B.Material) || MaterialCollides[B.Material];
			C->SetCollisionProfileName(bCollide ? TEXT("BlockAll") : TEXT("NoCollision"));
			C->SetCastShadow(!MaterialShadows.IsValidIndex(B.Material) || MaterialShadows[B.Material]);
			if (Materials.IsValidIndex(B.Material) && Materials[B.Material])
			{
				C->SetMaterial(0, Materials[B.Material]);
			}
			Make(C);
		}
		// Engine cube/cylinder are 100 cm, centered.
		C->AddInstance(FTransform(B.Rotation, B.Center, B.Size / 100.f));
	}

	for (const FKitLight& L : Lights)
	{
		ULocalLightComponent* C;
		if (L.SpotAngle > 0.f)
		{
			USpotLightComponent* S = NewObject<USpotLightComponent>(this, NAME_None, RF_Transactional);
			S->SetOuterConeAngle(L.SpotAngle);
			S->SetInnerConeAngle(L.SpotAngle * 0.6f);
			S->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
			C = S;
		}
		else
		{
			C = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
		}
		C->SetMobility(EComponentMobility::Movable);
		C->SetIntensityUnits(ELightUnits::Candelas);
		C->SetIntensity(L.Intensity);
		C->SetLightColor(L.Color);
		C->SetAttenuationRadius(L.Radius);
		C->SetCastShadows(L.bShadows);
		C->SetRelativeLocation(L.Location);
		Make(C);
	}

	for (const FKitText& T : Texts)
	{
		UTextRenderComponent* C = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transactional);
		C->SetText(FText::FromString(T.Text));
		C->SetWorldSize(T.Height);
		C->SetTextRenderColor(T.Color);
		C->SetHorizontalAlignment(EHTA_Center);
		C->SetVerticalAlignment(EVRTA_TextCenter);
		C->SetRelativeLocationAndRotation(T.Location, T.Rotation);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		if (TextMaterial)
		{
			C->SetTextMaterial(TextMaterial);
		}
		Make(C);
	}
}
