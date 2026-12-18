#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailTrack.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UBoxComponent;

/**
 * Railway line along the actor's X axis, running HalfLength each way (kilometres, so it reaches the horizon).
 * Gravel bed and two steel rails as one generated mesh, wooden sleepers as instances; all of it follows the
 * ground (street terrain where there is some, else GroundZ). An invisible wall along the whole line keeps
 * the player from crossing it.
 */
UCLASS()
class RC1_API ARailTrack : public AActor
{
	GENERATED_BODY()

public:
	ARailTrack();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float HalfLength = 300000.f;

	/** Ground height used away from the street's terrain (the big grass plane). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float GroundZ = -253.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float Gauge = 143.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float SleeperSpacing = 65.f;

	/** Distance between the centers of the two tracks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float TrackSpacing = 420.f;

	/** Sleepers are drawn out to this distance from the camera; the bed and rails go all the way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float SleeperCullDistance = 9000.f;

	/** Height of the invisible wall along the line. 0 = no wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float BlockerHeight = 600.f;

	/** Where a road crosses (local X); the bed is flush with the road there and planks fill between the rails. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float RoadCrossingX = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Track")
	float RoadCrossingHalfWidth = 450.f;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Sleepers;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Blocker;

private:
	float GroundAt(float LocalX) const;
};
