#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BoxKit.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct FKitBox
{
	GENERATED_BODY()

	/** Center, in actor space (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FVector Center = FVector::ZeroVector;
	/** Full size (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FVector Size = FVector(100.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FRotator Rotation = FRotator::ZeroRotator;
	/** Index into Materials. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") int32 Material = 0;
	/** 0 = box, 1 = cylinder, 2 = cone (apex up), 3 = sphere. All 100 cm engine shapes, centered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") int32 Shape = 0;
};

USTRUCT(BlueprintType)
struct FKitLight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FVector Location = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FLinearColor Color = FLinearColor::White;
	/** Candelas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") float Intensity = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") float Radius = 1000.f;
	/** Spot pointing down when > 0 (outer cone angle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") float SpotAngle = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") bool bShadows = false;
};

USTRUCT(BlueprintType)
struct FKitText
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FString Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FVector Location = FVector::ZeroVector;
	/** Text faces along this rotation's +X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FRotator Rotation = FRotator::ZeroRotator;
	/** Letter height (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") float Height = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit") FColor Color = FColor::White;
};

/**
 * A building or site made of simple boxes, cylinders, lights and text, all described by data (filled from Python).
 * Boxes are drawn as one instanced mesh per material, so a whole shop is a handful of draw calls.
 */
UCLASS()
class RC1_API ABoxKit : public AActor
{
	GENERATED_BODY()

public:
	ABoxKit();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	/** Per material: does it block (players, cameras)? Missing entries block. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<bool> MaterialCollides;

	/** Per material: does it cast shadows? Missing entries cast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<bool> MaterialShadows;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<FKitBox> Boxes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<FKitLight> Lights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TArray<FKitText> Texts;

	/** Material for texts (should use vertex color / be emissive). Empty = engine default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kit")
	TObjectPtr<UMaterialInterface> TextMaterial;

	/** Replace all boxes / lights / texts in one call (Python). */
	UFUNCTION(BlueprintCallable, Category = "Kit")
	void SetContents(const TArray<FKitBox>& InBoxes, const TArray<FKitLight>& InLights, const TArray<FKitText>& InTexts);

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;

private:
	void Rebuild();
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> Built;
};
