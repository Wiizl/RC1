#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrafficLight.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * Three-colour traffic light on a pole with an arm reaching over the road. The head faces the actor's +X (toward the
 * cars it controls); the arm runs along +Y. At night it's on "flashing yellow": red and green dark, yellow blinking.
 * Lens glow uses /Game/Suburb/Materials/M_SignalLens (made by Tools/street_ends.py).
 */
UCLASS()
class RC1_API ATrafficLight : public AActor
{
	GENERATED_BODY()

public:
	ATrafficLight();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float PoleHeight = 560.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float ArmLength = 450.f;

	/** Seconds for one on+off blink. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float BlinkPeriod = 1.2f;

	/** Offset into the blink cycle (0..1), so neighbouring lights can alternate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float BlinkPhase = 0.f;

	/** Brightness of the lit yellow lens. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float Glow = 40.f;

	/** Small light thrown on the road under the lit yellow lens (candela; 0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light")
	float LightIntensity = 6.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Pole;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Arm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Backplate;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RedLens;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> YellowLens;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GreenLens;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> YellowLight;

private:
	void Layout();
	void SetYellow(bool bOn);

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> YellowMid;
	float Clock = 0.f;
	bool bYellowOn = true;
};
