#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AutoSlidingDoor.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;

/**
 * Automatic shop entrance: two framed glass leaves that slide apart along local X when any pawn comes within
 * OpenRadius, and close again after it leaves. The doorway is centered on the actor, floor at Z = 0, facing +Y/-Y.
 */
UCLASS()
class RC1_API AAutoSlidingDoor : public AActor
{
	GENERATED_BODY()

public:
	AAutoSlidingDoor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Clear opening width (both leaves together). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float Width = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float Height = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenRadius = 320.f;

	/** Seconds to open or close. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenTime = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<UMaterialInterface> GlassMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<UMaterialInterface> FrameMaterial;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LeafL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LeafR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GlassL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GlassR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> FrameL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> FrameR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Header;

private:
	float Alpha = 0.f;
	float CheckTimer = 0.f;
	bool bWantOpen = false;
	void Place();
};
