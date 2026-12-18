#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Backdrop.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EBackdropKind : uint8
{
	Mountains,
	City,
	/** Soft band of night mist near the horizon, fading up and toward both ends of the arc. */
	Haze
};

/**
 * Far-away scenery drawn as flat, unlit silhouettes on an arc around the actor (km away, inside the star dome):
 * layered mountain ridges, or a city skyline with lit windows and a glow of light pollution above it.
 * A handful of big triangles, no lighting, no shadows, no collision, so it costs almost nothing.
 * Materials /Game/Suburb/Sky/M_Backdrop and M_BackdropGlow are made by Tools/backdrop.py.
 */
UCLASS()
class RC1_API ABackdrop : public AActor
{
	GENERATED_BODY()

public:
	ABackdrop();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	EBackdropKind Kind = EBackdropKind::Mountains;

	/** Distance from the actor, cm. Keep it under the star dome (8 km). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	float Radius = 600000.f;

	/** Direction of the middle of the arc (yaw, degrees) and how wide the arc is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	float CenterYaw = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	float ArcDegrees = 140.f;

	/** Tallest peak / building, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	float MaxHeight = 70000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	int32 Seed = 7;

	/** Silhouette colours: farthest layer (or top of buildings) and nearest layer (or bottom). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FLinearColor FarColor = FLinearColor(0.018f, 0.022f, 0.04f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FLinearColor NearColor = FLinearColor(0.006f, 0.007f, 0.012f);

	/** Mountains: faint moonlit tint on the highest ridges. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FLinearColor PeakColor = FLinearColor(0.045f, 0.05f, 0.07f);

	/** City: lit windows and the glow above the skyline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FLinearColor WindowColor = FLinearColor(1.f, 0.72f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop", meta = (ClampMin = "0", ClampMax = "1"))
	float LitWindows = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FLinearColor GlowColor = FLinearColor(0.16f, 0.09f, 0.04f);

	/** Haze: opacity at the horizon (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop", meta = (ClampMin = "0", ClampMax = "1"))
	float HazeOpacity = 0.85f;

private:
	void BuildHaze(class FBackdropMesh& Haze);
	void BuildMountains(class FBackdropMesh& Solid);
	void BuildCity(class FBackdropMesh& Solid, class FBackdropMesh& Lights, class FBackdropMesh& Glow);
	FVector OnArc(float T, float R, float Z) const;
};
