#include "FlickerLight.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AFlickerLight::AFlickerLight()
{
	PointLightComponent = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	PointLightComponent->SetMobility(EComponentMobility::Movable);
	RootComponent = PointLightComponent;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AFlickerLight::BeginPlay()
{
	Super::BeginPlay();
	BaseIntensity = PointLightComponent ? PointLightComponent->Intensity : 0.f;
	Rng.Initialize(FMath::Rand() ^ GetUniqueID());
	Timer = Rng.FRandRange(0.f, CalmTime.Y);
	if (!bFlicker)
	{
		return;
	}

	// The lamp this light hangs under: dim its emissive (glowing) material slots along with the light.
	if (AActor* Lamp = GetAttachParentActor())
	{
		TArray<UStaticMeshComponent*> Meshes;
		Lamp->GetComponents<UStaticMeshComponent>(Meshes);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			{
				UMaterialInterface* Mat = Mesh->GetMaterial(Slot);
				if (!Mat)
				{
					continue;
				}
				TArray<FMaterialParameterInfo> Infos;
				TArray<FGuid> Ids;
				Mat->GetAllScalarParameterInfo(Infos, Ids);
				TArray<TPair<FName, float>> Params;
				for (const FMaterialParameterInfo& Info : Infos)
				{
					const FString Name = Info.Name.ToString();
					if (Name.Contains(TEXT("Emissive")) || Name.Contains(TEXT("Glow")) || Name.Contains(TEXT("Brightness")))
					{
						float Value = 0.f;
						Mat->GetScalarParameterValue(Info, Value);
						Params.Add({ Info.Name, Value });
					}
				}
				if (Params.Num() > 0)
				{
					Glow.Add(Mesh->CreateDynamicMaterialInstance(Slot, Mat));
					GlowParams.Add(Params);
				}
			}
		}
	}
	SetActorTickEnabled(true);
}

void AFlickerLight::Apply(float NewLevel)
{
	if (FMath::IsNearlyEqual(NewLevel, Shown, 0.01f))
	{
		return;
	}
	Shown = NewLevel;
	if (PointLightComponent)
	{
		PointLightComponent->SetIntensity(BaseIntensity * NewLevel);
	}
	for (int32 i = 0; i < Glow.Num(); ++i)
	{
		if (Glow[i])
		{
			for (const TPair<FName, float>& P : GlowParams[i])
			{
				Glow[i]->SetScalarParameterValue(P.Key, P.Value * FMath::Max(0.02f, NewLevel));
			}
		}
	}
}

void AFlickerLight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Timer -= DeltaSeconds;
	if (!bInFit)
	{
		Level = 1.f;
		if (Timer <= 0.f)
		{
			bInFit = true;
			bBlackout = Rng.FRand() < BlackoutChance;
			Timer = bBlackout ? Rng.FRandRange(0.8f, 2.5f) : Rng.FRandRange(FitTime.X, FitTime.Y);
			Toggle = 0.f;
		}
	}
	else if (Timer <= 0.f)
	{
		bInFit = false;
		Timer = Rng.FRandRange(CalmTime.X, CalmTime.Y);
		Level = 1.f;
	}
	else if (bBlackout)
	{
		// Mostly dark, with a faint buzz now and then.
		Toggle -= DeltaSeconds;
		if (Toggle <= 0.f)
		{
			Level = Rng.FRand() < 0.15f ? Rng.FRandRange(0.2f, 0.5f) : 0.f;
			Toggle = Rng.FRandRange(0.05f, 0.3f);
		}
	}
	else
	{
		// Stutter: quick random blips between off, dim and full.
		Toggle -= DeltaSeconds;
		if (Toggle <= 0.f)
		{
			const float R = Rng.FRand();
			Level = R < 0.45f ? 0.f : (R < 0.7f ? Rng.FRandRange(0.25f, 0.6f) : 1.f);
			Toggle = Rng.FRandRange(0.03f, 0.14f);
		}
	}
	Apply(Level);
}
