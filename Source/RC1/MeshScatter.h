#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MeshScatter.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Scatters instances of one static mesh (e.g. Starter Content SM_Bush) over a rectangle,
 * or along a line when Size.Y is 0. Uses one instanced component, so hundreds of plants are cheap.
 */
UCLASS()
class RC1_API AMeshScatter : public AActor
{
	GENERATED_BODY()

public:
	AMeshScatter();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	TObjectPtr<UStaticMesh> Mesh;

	/** Area in cm (X by Y), centered on the actor. Y = 0 scatters along a line on X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FVector Size = FVector(400.f, 400.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter", meta = (ClampMin = "1"))
	int32 Count = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FVector2D ScaleRange = FVector2D(0.7f, 1.2f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	float SinkDepth = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	bool bCollide = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	int32 Seed = 1;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Scatter")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};
