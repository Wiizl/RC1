#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BlockoutActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Base for actors built from engine basic shapes with flat colors. Subclasses generate
 * their parts in BuildParts(), which runs from the construction script so the result
 * shows in the editor and in play.
 */
UCLASS(Abstract)
class RC1_API ABlockoutActor : public AActor
{
	GENERATED_BODY()

public:
	ABlockoutActor();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	/** Packaged games load placed actors without running their construction scripts, so parts are rebuilt here. */
	virtual void BeginPlay() override;

	virtual void BuildParts() {}

	/** Merges the static parts under Root into one instanced component per mesh+material, so a house draws in a few
	 *  dozen batches instead of hundreds. Movable parts (doors, flaps) and hidden parts stay separate. */
	void BatchParts();

	UPROPERTY(VisibleAnywhere, Category = "Blockout")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> RampMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> GlassMaterial;

	UPROPERTY(Transient)
	TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> MaterialCache;

	/** Tags added to every part created while they are set. */
	TArray<FName> ActiveTags;
	/** Parent for new parts (null = Root). Parts under a non-root parent are movable. */
	TObjectPtr<USceneComponent> ActiveParent = nullptr;

	UMaterialInterface* GetColorMaterial(const FLinearColor& Color);
	UMaterialInterface* GetGlassMaterial();

	/** Generic part: Center is the mesh center (basic shapes are centered, 100 units). */
	UStaticMeshComponent* AddPart(UStaticMesh* Mesh, const FVector& Center, const FVector& Size, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator, bool bCollide = true, bool bShadow = true);

	/** Box resting on Bottom (center of its bottom face). */
	UStaticMeshComponent* Box(const FVector& Bottom, const FVector& Size, const FLinearColor& Color, bool bCollide = true, bool bShadow = true, float Yaw = 0.f);
	/** Axis-aligned box from two corners. */
	UStaticMeshComponent* BoxMinMax(const FVector& Min, const FVector& Max, const FLinearColor& Color, bool bCollide = true, bool bShadow = true);
	UStaticMeshComponent* Cyl(const FVector& Bottom, float Diameter, float Height, const FLinearColor& Color, bool bCollide = true, bool bShadow = true);
	UStaticMeshComponent* Ball(const FVector& Center, const FVector& Size, const FLinearColor& Color, bool bCollide = true, bool bShadow = true);
	UStaticMeshComponent* Cone(const FVector& Bottom, float Diameter, float Height, const FLinearColor& Color, bool bCollide = true, bool bShadow = true);
	/** Ramp wedge: Corner is the mesh pivot, Size in cm. Vertical face at local Y=0, slope down toward +Y. */
	UStaticMeshComponent* Ramp(const FVector& Corner, const FVector& Size, const FLinearColor& Color, float Yaw = 0.f, bool bCollide = true);
	/** Box rotated by Yaw around Origin; Local is the bottom-center offset in the rotated frame. */
	UStaticMeshComponent* YawBox(const FVector& Origin, float Yaw, const FVector& Local, const FVector& Size, const FLinearColor& Color, bool bCollide = true, bool bShadow = false);

	// Shared props (bottom-center, local). Yaw: local +X is the car's forward.
	void Car(const FVector& Bottom, float Yaw, const FLinearColor& Color);
	void TrashCan(const FVector& Bottom, const FLinearColor& Color = FLinearColor(0.12f, 0.3f, 0.16f));

	/** A pre-made static mesh with its own materials (e.g. Starter Content props). Null mesh = nothing. */
	UStaticMeshComponent* MeshPart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollide = true, bool bShadow = true);
};
