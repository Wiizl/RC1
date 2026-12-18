#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrassField.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Covers the street's lawns with grass clumps: only where the ground is the street's grass (not sidewalks, walks,
 * driveways, walls, stairs, or under houses and props). Each lot gets its own grass height, so some lawns look
 * freshly mowed and others overgrown. No shadows, no collision, culled past CullDistance.
 * Press Rebuild (or change any setting) after moving houses or props.
 */
UCLASS()
class RC1_API AGrassField : public AActor
{
	GENERATED_BODY()

public:
	AGrassField();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	TObjectPtr<UStaticMesh> Mesh;

	/** Clumps per square metre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass", meta = (ClampMin = "0.1", ClampMax = "20"))
	float Density = 3.f;

	/** Grass farther than this from the camera is not drawn (cm). The ground's grass texture takes over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	float CullDistance = 4000.f;

	/** Only lawns within this distance of the road's centre line get grass (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	float MaxDistanceFromRoad = 4500.f;

	/** Grass height for lots with no entry in LotHeights (1 = about 20 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	float DefaultHeight = 1.f;

	/** Grass height per street lot, in the street's lot order. Missing entries are picked at random from Seed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	TArray<float> LotHeights;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	int32 Seed = 3;

	/** Keep clumps this far (cm) from anything that isn't flat lawn: walls, stairs, walks, kerbs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grass")
	float EdgeClearance = 30.f;

	/** Tick to rebuild now (e.g. after moving a house). */
	UPROPERTY(EditAnywhere, Category = "Grass")
	bool bRebuild = false;

	UPROPERTY(VisibleAnywhere, Category = "Grass")
	int32 InstanceCount = 0;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Grass")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};
