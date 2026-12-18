#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FlickerLight.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;

/**
 * Point light for street lamps. With bFlicker on it misbehaves now and then: short stutters, quick blinks and the
 * odd blackout of a second or two, at random. If it's attached to a lamp mesh, the lamp's glowing glass dims with it.
 */
UCLASS()
class RC1_API AFlickerLight : public AActor
{
	GENERATED_BODY()

public:
	AFlickerLight();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UPointLightComponent> PointLightComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker")
	bool bFlicker = false;

	/** Seconds of steady light between fits of flickering (random in this range). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker")
	FVector2D CalmTime = FVector2D(2.f, 9.f);

	/** How long a fit of flickering lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker")
	FVector2D FitTime = FVector2D(0.3f, 1.6f);

	/** Chance that a fit is a blackout (light stays off) instead of stuttering. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flicker", meta = (ClampMin = "0", ClampMax = "1"))
	float BlackoutChance = 0.2f;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void Apply(float Level);

	float BaseIntensity = 0.f;
	float Timer = 0.f;      // time left in the current calm/fit phase
	float Toggle = 0.f;     // time left in the current on/off blip inside a fit
	bool bInFit = false;
	bool bBlackout = false;
	float Level = 1.f;
	float Shown = 1.f;
	FRandomStream Rng;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Glow;
	TArray<TArray<TPair<FName, float>>> GlowParams;
};
