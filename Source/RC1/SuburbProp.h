#pragma once

#include "CoreMinimal.h"
#include "BlockoutActor.h"
#include "SuburbProp.generated.h"

class UMaterialInterface;

UENUM(BlueprintType)
enum class ESuburbPropType : uint8
{
	Ground,
	Road,
	Sidewalk,
	Driveway,
	Tree,
	PineTree,
	Bush,
	Hedge,
	Fence,
	LampPost,
	Mailbox,
	TrashCan,
	Car,
	Hydrant,
	PicnicTable,
	Flowers,
	Path
};

/** Neighborhood dressing built from basic shapes. Size is used by flat pieces and Fence/Hedge (X = length). */
UCLASS()
class RC1_API ASuburbProp : public ABlockoutActor
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	ESuburbPropType Type = ESuburbPropType::Tree;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FVector Size = FVector(400.f, 400.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FLinearColor Color = FLinearColor(0.3f, 0.5f, 0.2f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	int32 Seed = 1;

	/** Ground, Road, Sidewalk, Driveway, Path: material for the main surface (empty = flat Color). For textures that tile
	 *  across big surfaces, use an instance of /Game/Suburb/Materials/M_WorldTiled (e.g. MI_Road_Asphalt). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UMaterialInterface> SurfaceMaterial;

protected:
	virtual void BuildParts() override;
};
