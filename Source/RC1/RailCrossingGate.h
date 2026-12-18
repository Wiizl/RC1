#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailCrossingGate.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UBoxComponent;

/**
 * Level-crossing barrier, closed: a post with a crossbuck sign and two red lights that flash in turn, and a red and
 * white striped arm lowered across the road along +Y. The arm and the space under it block the player.
 */
UCLASS()
class RC1_API ARailCrossingGate : public AActor
{
	GENERATED_BODY()

public:
	ARailCrossingGate();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crossing")
	float ArmLength = 760.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crossing")
	float ArmHeight = 100.f;

	/** Seconds per full left-right flash cycle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crossing")
	float FlashPeriod = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crossing")
	float Glow = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crossing")
	float LightIntensity = 5.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Post;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrossA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CrossB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LightBar;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LampL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LampR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GateBox;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Arm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Glare;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Blocker;

private:
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MidL;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MidR;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Stripes;
	float Clock = 0.f;
	int32 Lit = -1;
};
