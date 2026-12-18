#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SuburbStreet.generated.h"

class USplineComponent;
class UProceduralMeshComponent;
class UMaterialInterface;

/** One house lot along the street, in street coordinates (distance along the road spline, side of the road). */
USTRUCT(BlueprintType)
struct FStreetLot
{
	GENERATED_BODY()

	/** +1 = right of the spline direction, -1 = left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	int32 Side = 1;

	/** Lot frontage along the road, as distances along the spline (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	float SStart = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	float SEnd = 2600.f;

	/** Yard height above (+) or below (-) the street, cm. From WallMinHeight up it gets a stone retaining wall and stairs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	float Height = 0.f;

	/** Where the front walk / stairs meet the sidewalk (distance along the spline). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	float WalkS = 1300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lot")
	float StairWidth = 160.f;
};

/** A round hill in the terrain: flat top, smooth slope down to the surrounding ground. */
USTRUCT(BlueprintType)
struct FStreetHill
{
	GENERATED_BODY()

	/** Center in street coordinates: distance along the spline and signed distance across it (+ = right side). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hill")
	float S = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hill")
	float D = -3000.f;

	/** Radius of the flat top, and width of the slope around it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hill")
	float TopRadius = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hill")
	float Falloff = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hill")
	float Height = 300.f;
};

/** A paved strip (front walk or driveway) draped over the ground between two points. */
USTRUCT(BlueprintType)
struct FStreetStrip
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strip")
	FVector A = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strip")
	FVector B = FVector(100.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strip")
	float Width = 120.f;

	/** false = front walk, true = driveway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strip")
	bool bDriveway = false;
};

/**
 * The whole street as one generated mesh: a road that follows the spline (bends and all), curbs, sidewalks,
 * dashed center line, and the ground on both sides with each lot raised or lowered. Lots that sit well above or below
 * the street get a stone retaining wall along the sidewalk and stone stairs. Edit the spline points to reshape the road;
 * everything regenerates. Other actors can ask GetGroundZ() for the ground height anywhere.
 */
UCLASS()
class RC1_API ASuburbStreet : public AActor
{
	GENERATED_BODY()

public:
	ASuburbStreet();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Street")
	TObjectPtr<USplineComponent> Spline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Street")
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Lots")
	TArray<FStreetLot> Lots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Lots")
	TArray<FStreetStrip> Strips;

	/** Hills added to the terrain (they ease out toward the outer rim like everything else). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Lots")
	TArray<FStreetHill> Hills;

	// --- Shape -------------------------------------------------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float RoadHalfWidth = 390.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float CurbWidth = 20.f;

	/** Outer edge of the sidewalk, measured from the road center. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float SidewalkOuter = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float CurbHeight = 15.f;

	/** Length (along the street) of the sloped sidewalk on each side of a driveway, where the curb drops to road level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float DrivewayFlare = 90.f;

	/** Height of the land around the town. The road slopes down to it over EndSlope at both ends of the spline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float BaseZ = -250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float EndSlope = 3000.f;

	/** How far the generated ground reaches from the road center (less on the inside of tight bends). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float Reach = 6000.f;

	/** Width of the outer band where the ground eases down to BaseZ. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float RimBlend = 1600.f;

	/** Width of the grassy slope between neighbouring lots of different heights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float LotBlend = 400.f;

	/** Lots without a wall slope up/down from the sidewalk over this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float YardSlope = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float WallMinHeight = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float WallThickness = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float StepRise = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float StepTread = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Shape")
	float RowSpacing = 50.f;

	// --- Look --------------------------------------------------------------------------------------------------
	/** Road surface. The dashed center line uses the same material with its "Paint" parameter on (M_WorldTiled_MS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> RoadMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> SidewalkMaterial;

	/** Curb face and the CurbWidth strip on top of it, along the street and around the cul-de-sac and crossing.
	 *  Empty: uses CurbColor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> CurbMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> GrassMaterial;

	/** Retaining walls and stairs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> StoneMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> WalkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	TObjectPtr<UMaterialInterface> DrivewayMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	FLinearColor GrassColor = FLinearColor(0.2f, 0.36f, 0.12f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	FLinearColor ConcreteColor = FLinearColor(0.55f, 0.54f, 0.52f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	FLinearColor CurbColor = FLinearColor(0.6f, 0.59f, 0.57f);

	/** Thin lines across the sidewalk every 150 cm (concrete expansion joints). Turn off for tiled or textured sidewalks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	bool bSidewalkJoints = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials", meta = (EditCondition = "bSidewalkJoints"))
	FLinearColor JointColor = FLinearColor(0.44f, 0.43f, 0.42f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	FLinearColor WalkColor = FLinearColor(0.62f, 0.58f, 0.52f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Materials")
	FLinearColor LaneColor = FLinearColor(0.9f, 0.75f, 0.1f);

	// --- Street ends ------------------------------------------------------------------------------------------
	/** Where the paved road starts along the spline (the cul-de-sac sits just before it). 0 = spline start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float RoadStartS = 0.f;

	/** Where the paved road ends along the spline (the crossing sits just after it). 0 = spline end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float RoadEndS = 0.f;

	/** Paved road range actually used. */
	UFUNCTION(BlueprintCallable, Category = "Street")
	float GetRoadStartS() const { return FMath::Clamp(RoadStartS, 0.f, Length); }

	UFUNCTION(BlueprintCallable, Category = "Street")
	float GetRoadEndS() const { return RoadEndS > 0.f ? FMath::Clamp(RoadEndS, GetRoadStartS(), Length) : Length; }

	/** Round turnaround (cul-de-sac) past the start of the spline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	bool bCulDeSac = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float CulDeSacRadius = 1100.f;

	/** Radius of the curb curves where the road widens into the turnaround. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float CulDeSacFillet = 600.f;

	/** Four-way crossing past the end of the spline: a cross street and the road continuing straight on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	bool bIntersection = true;

	/** Rounded curb radius at the four corners. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float CornerRadius = 500.f;

	/** How far the cross street runs each way past the corners. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float CrossLength = 5000.f;

	/** How far the road continues straight on past the crossing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Street|Ends")
	float ThroughLength = 4000.f;

	/** World transform of the crossing: location = its center on the road surface, X = along this street (away from it), Y = along the cross street. */
	UFUNCTION(BlueprintCallable, Category = "Street")
	FTransform GetIntersectionTransform() const;

	/** World transform of the cul-de-sac: location = center of the turnaround on the road surface, X = toward the street. */
	UFUNCTION(BlueprintCallable, Category = "Street")
	FTransform GetCulDeSacTransform() const;

	// --- Queries (Python / Blueprint) ---------------------------------------------------------------------------
	/** Top of whatever you'd stand on at this XY: road, sidewalk, stairs or ground. */
	UFUNCTION(BlueprintCallable, Category = "Street")
	float GetGroundZ(const FVector& WorldLocation) const;

	/** (distance along spline, signed distance from the road center; + = right of the spline direction). */
	UFUNCTION(BlueprintCallable, Category = "Street")
	FVector2D ToStreetCoords(const FVector& WorldLocation) const;

	/** World point at street coords, Z on the ground surface. */
	UFUNCTION(BlueprintCallable, Category = "Street")
	FVector StreetPoint(float S, float D) const;

	/** Road direction at S (yaw only). */
	UFUNCTION(BlueprintCallable, Category = "Street")
	FRotator StreetRotation(float S) const;

	UFUNCTION(BlueprintCallable, Category = "Street")
	float StreetLength() const;

	/** Distance from the road center to the front of the lot's retaining wall (0 when it has none). */
	UFUNCTION(BlueprintCallable, Category = "Street")
	float LotWallD(int32 LotIndex) const;

	/** Distance from the road center where the lot's flat yard starts (behind the wall/stairs or the slope). */
	UFUNCTION(BlueprintCallable, Category = "Street")
	float LotYardD(int32 LotIndex) const;

	/** Road surface height at S (the road dips toward BaseZ at both ends). */
	UFUNCTION(BlueprintCallable, Category = "Street")
	float RoadZ(float S) const;

	/** Ground height from the first ASuburbStreet in the world; false if there is none or the point is off the street. */
	static bool FindGroundZ(const UWorld* World, const FVector& WorldLocation, float& OutZ);

private:
	struct FSample
	{
		FVector P;    // local, Z = 0
		FVector T;    // tangent (flat, normalized)
		FVector R;    // right (flat, normalized)
		float S = 0.f;
		float Turn = 0.f; // curvature, + = turning right
	};
	TArray<FSample> Samples;

	/** Where driveways cross the sidewalk: (S center, side, half width). Rebuilt with the samples. */
	TArray<FVector> DriveCuts;

	/** 0..1: how far the curb and sidewalk are dropped to road level at S on this side (1 across a driveway). */
	float CurbDrop(float S, int32 Side) const;

	/** Height of the curb/sidewalk top above RoadZ at S on this side. */
	float SidewalkTop(float S, int32 Side) const { return FMath::Lerp(CurbHeight, 2.f, CurbDrop(S, Side)); }
	float Length = 0.f;

	void BuildSamples();
	void SampleAt(float S, FVector& P, FVector& T, FVector& R) const;
	float ReachAt(float S, int32 Side) const;
	float LotWeight(const FStreetLot& Lot, float S) const;
	float LotProfile(const FStreetLot& Lot, float D) const;
	float GroundAt(float S, float D) const; // terrain only (no road/sidewalk), absolute Z
	bool HasWall(const FStreetLot& Lot) const { return FMath::Abs(Lot.Height) >= WallMinHeight; }
	int32 StepCount(const FStreetLot& Lot) const;
	float WallD(const FStreetLot& Lot) const;
	float StairTopAt(const FVector2D& SD, bool& bOnStairs) const;
	UMaterialInterface* ColorMaterial(const FLinearColor& Color);
	void BuildEnds(UMaterialInterface* RoadMat, UMaterialInterface* PaintMat, UMaterialInterface* WalkMat, UMaterialInterface* CurbMat);
	/** Ground height (local Z) at a local XY point: the generated terrain where there is some, else BaseZ. */
	float TerrainAtLocal(const FVector& LocalXY) const;
};
