#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCInteractable.h"
#include "SlidingWardrobe.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UMaterialInterface;

/**
 * A wardrobe made of separate static mesh parts (carcass, shelf, rail, clothes, two sliding doors,
 * mirror, handles) with textured Starter Content materials. Press E nearby to slide the doors.
 * Every part is a normal component, so a Blueprint child (BP_SlidingWardrobe) can swap meshes and
 * materials. Origin is bottom center; the back is at +Y, the doors face -Y.
 */
UCLASS()
class RC1_API ASlidingWardrobe : public AActor, public IRCInteractable
{
	GENERATED_BODY()

public:
	ASlidingWardrobe();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe", meta = (ClampMin = "80"))
	float Width = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe", meta = (ClampMin = "120"))
	float Height = 210.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe", meta = (ClampMin = "40"))
	float Depth = 62.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe|Materials")
	TObjectPtr<UMaterialInterface> BodyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe|Materials")
	TObjectPtr<UMaterialInterface> DoorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe|Materials")
	TObjectPtr<UMaterialInterface> MirrorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wardrobe|Materials")
	TObjectPtr<UMaterialInterface> MetalMaterial;

	UFUNCTION(BlueprintCallable, Category = "Wardrobe")
	void ToggleDoors();

	// IRCInteractable
	virtual int32 FindInteraction(const UPrimitiveComponent* Trigger) const override;
	virtual bool IsInteractive(int32 Index) const override { return Index == 0; }
	virtual FString GetPrompt(int32 Index) const override;
	virtual FVector GetPromptLocation(int32 Index) const override;
	virtual void Interact(int32 Index, const AActor* By) override { ToggleDoors(); }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Back;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> LeftSide;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> RightSide;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Top;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Plinth;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Shelf;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Rail;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> LeftDoor;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> RightDoor;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> LeftHandle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> RightHandle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UStaticMeshComponent> Mirror;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TArray<TObjectPtr<UStaticMeshComponent>> Clothes;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Parts") TObjectPtr<UBoxComponent> Trigger;

private:
	UStaticMeshComponent* MakePart(const TCHAR* Name, USceneComponent* Parent, bool bCollide);
	void Place(UStaticMeshComponent* Part, const FVector& Center, const FVector& Size, UMaterialInterface* Material);

	bool bOpen = false;
	float Alpha = 0.f;
	FVector LeftDoorClosed = FVector::ZeroVector;
	float SlideDistance = 70.f;
};
