#pragma once

#include "CoreMinimal.h"
#include "BlockoutActor.h"
#include "RCInteractable.h"
#include "SuburbHouse.generated.h"

class UBoxComponent;
class UPrimitiveComponent;

UENUM()
enum class EHouseDoorKind : uint8
{
	Hinged,
	Sliding,
	Garage,
	CatFlap,
	Hint
};

/** A pre-made prop (static mesh or actor class) the house wants at a spot, relative to the house. */
USTRUCT(BlueprintType)
struct FHousePropSpot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "House") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "House") TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "House") TSubclassOf<AActor> ActorClass;
	UPROPERTY(BlueprintReadOnly, Category = "House") FTransform Relative;
	UPROPERTY(BlueprintReadOnly, Category = "House") bool bCollide = true;
	UPROPERTY(BlueprintReadOnly, Category = "House") bool bShadow = true;
};

/** One moving opening of a house (door, sliding door, garage door, cat flap) or a hint spot (open window). */
USTRUCT()
struct FHouseDoor
{
	GENERATED_BODY()

	/** Moving part; its parent frame plus ClosedLocation/ClosedRotation is the closed pose. Local X runs along the wall. */
	UPROPERTY() TObjectPtr<USceneComponent> Pivot;
	UPROPERTY() TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY() EHouseDoorKind Kind = EHouseDoorKind::Hinged;
	UPROPERTY() FVector ClosedLocation = FVector::ZeroVector;
	UPROPERTY() FRotator ClosedRotation = FRotator::ZeroRotator;
	/** +1 if the inside of the house is toward the pivot's local +Y, else -1. */
	UPROPERTY() float InSign = 1.f;
	/** Slide distance for sliding doors. */
	UPROPERTY() float Travel = 0.f;
	/** Where the prompt is drawn, actor-local. */
	UPROPERTY() FVector PromptLocal = FVector::ZeroVector;
	UPROPERTY() FString Label;
	/** Garage: the door sections (children of Pivot) and their closed locations; they run up and along the ceiling. */
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TArray<FVector> PartClosed;
	UPROPERTY() float OpenHeight = 0.f;

	float Alpha = 0.f;
	float Target = 0.f;
	float Sign = 1.f;
};

/**
 * A walk-in suburban house built from basic shapes. Preset (0-9) picks the footprint,
 * number of floors, garage, room layout and entrances. Front faces local -Y.
 */
UCLASS()
class RC1_API ASuburbHouse : public ABlockoutActor, public IRCInteractable
{
	GENERATED_BODY()

public:
	ASuburbHouse();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "House", meta = (ClampMin = "0", ClampMax = "9"))
	int32 Preset = 0;

	/** Footprint: 0 = rectangle, 1 = L (one single-story wing out the back, on the side away from the garage),
	 *  2 = U (wings out the back on both sides, around a small courtyard). Best on single-story presets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "House", meta = (ClampMin = "0", ClampMax = "2"))
	int32 Shape = 0;

	/** Off: pre-made props (sofa, chairs, lamps, wardrobes) are built into the house. On: the house leaves them out and
	 *  Tools/bake_props.py places them as separate actors attached to the house, which you can move, rotate or delete. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "House")
	bool bPropsAsActors = false;

	/** Props from the last build, for Tools/bake_props.py. */
	UFUNCTION(BlueprintCallable, Category = "House")
	TArray<FHousePropSpot> GetPropSpots() const { return PropSpots; }

	/** Finds the door a trigger belongs to, or INDEX_NONE. */
	virtual int32 FindInteraction(const UPrimitiveComponent* Trigger) const override;
	virtual bool IsInteractive(int32 Index) const override;
	virtual FString GetPrompt(int32 Index) const override;
	virtual FVector GetPromptLocation(int32 Index) const override;
	virtual void Interact(int32 Index, const AActor* By) override;

	virtual void Tick(float DeltaSeconds) override;

	/** Opens or closes every garage door of this house (gameplay scripts, tests). Play mode only. */
	UFUNCTION(BlueprintCallable, Category = "House")
	void SetGarageDoorsOpen(bool bOpen);


protected:
	virtual void BeginPlay() override;
	virtual void BuildParts() override;

	UPROPERTY()
	TArray<FHouseDoor> Doors;

public:
	// --- Build data (filled from the preset) ---
	enum class ERoom : uint8 { Living, Kitchen, Dining, Bedroom, Kids, Bath, Hall, Office, Laundry };
	enum class EOpen : uint8 { Door, DoorCat, Sliding, OpenWindow, CatFlapWall, Window, Doorway, InnerDoor, GarageDoor };
	enum class ESide : uint8 { Front, Back, Left, Right };

	struct FRoom { float X0, Y0, X1, Y1; ERoom Type; int32 Floor; };
	struct FOpenSpec { ESide Side; int32 Floor; float Pos; EOpen Kind; };

	/** A straight wall: points are Origin + Dir * Along + In * U (U = 0 is one face, U = Thick is the other). */
	struct FWall
	{
		FVector2D Origin;
		FVector2D Dir;
		FVector2D In;
		float Len = 0.f;
		float Thick = 15.f;
		bool bExterior = true;
		FLinearColor Outer;
		FLinearColor Inner;
	};
	/** Opening in a wall, along range [A0, A1], height range [Z0, Z1] (actor-local z). */
	struct FOpening { float A0, A1, Z0, Z1; EOpen Kind; };

private:
	struct FSpan { float A0, A1; };
	struct FRoomCtx
	{
		FBox2D Inner;
		ERoom Type;
		int32 Floor;
		float Z;
		TArray<FBox2D> Placed;
	};

	void LoadPreset();
	void BuildWall(const FWall& W, float Z0, float Z1, TArray<FOpening> Openings);
	void BuildOpeningFill(const FWall& W, const FOpening& O);
	FVector WallPoint(const FWall& W, float A, float U, float Z) const;
	UStaticMeshComponent* WallBox(const FWall& W, float A0, float A1, float U0, float U1, float Z0, float Z1, const FLinearColor& Color, bool bCollide, bool bShadow = true);
	USceneComponent* MakePivot(const FVector& Location, const FRotator& Rotation);
	UBoxComponent* MakeTrigger(const FVector& Center, float Yaw, const FVector& Extent, FName Tag);

	void BuildHingedDoor(const FWall& W, const FOpening& O, bool bCatFlap, const FLinearColor& Color, const FString& Label);
	void BuildSlidingDoor(const FWall& W, const FOpening& O);
	void BuildGarageDoor(const FWall& W, const FOpening& O);
	void BuildWindow(const FWall& W, const FOpening& O, bool bOpen);

	void BuildStairs(int32 Floor);
	void BuildRoof();
	void BuildGarage();
	void BuildPorch();
	void BuildWing(float X0, float X1, ERoom Type);
	bool InWing(float X, float Margin) const;
	TArray<FVector2D> WingSpans;
	void FurnishRoom(FRoomCtx& Ctx);
	bool FindSpot(FRoomCtx& Ctx, float Len, float Depth, bool bTall, bool bCenterFirst, FVector& OutPos, float& OutYaw, int32 OnlyEdge = -1);

	// Furniture pieces (Origin = bottom-center against the wall, local +Y points at the wall).
	void Sofa(const FVector& O, float Yaw, float Len, const FLinearColor& C);
	void Bed(const FVector& O, float Yaw, float Wid, const FLinearColor& Blanket);
	void Wardrobe(const FVector& O, float Yaw, float Len);
	void Bookshelf(const FVector& O, float Yaw, float Len, float H);
	void KitchenRun(const FVector& O, float Yaw, float Len);
	void Fridge(const FVector& O, float Yaw);
	void TableWithChairs(const FVector& Center, float W, float D, int32 Chairs, const FLinearColor& C);
	void Rug(const FVector& Center, float SX, float SY, const FLinearColor& C);
	void Bathtub(const FVector& O, float Yaw);
	void Toilet(const FVector& O, float Yaw);
	void Vanity(const FVector& O, float Yaw);
	void Desk(const FVector& O, float Yaw);
	void TVStand(const FVector& O, float Yaw);
	void Washer(const FVector& O, float Yaw, const FLinearColor& C);
	void Plant(const FVector& O);
	void Nightstand(const FVector& O, float Yaw);

	// Preset data.
	float W = 1200.f, D = 1000.f;
	float HW = 600.f, HD = 500.f;
	int32 Floors = 1;
	int32 GarageSide = 0;
	float GarageW = 650.f, GarageD = 700.f;
	bool bPorch = false;
	bool bChimney = false;
	bool bStairRight = true;
	float StairY0 = -300.f;
	FLinearColor Siding, Trim, Roof, DoorColor, Paint, Accent;
	TArray<FRoom> Rooms;
	TArray<FOpenSpec> Opens;

	/** Door/doorway spans per floor, as segments, used to keep furniture clear. */
	struct FDoorSeg { int32 Floor; FVector2D P0, P1; bool bDoor; };
	TArray<FDoorSeg> DoorSegs;

	FRandomStream Rng;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> CouchMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> ChairMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> LampMesh;
	TWeakObjectPtr<APawn> CachedPlayer;
	UPROPERTY(Transient) TArray<FHousePropSpot> PropSpots;
	/** Records a pre-made mesh prop; builds it in unless bPropsAsActors. False if the mesh is missing. */
	bool PropMesh(const TCHAR* Name, UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollide, bool bShadow);

public:
	static constexpr float T = 15.f;         // exterior wall thickness
	static constexpr float PT = 10.f;        // partition thickness
	static constexpr float FH = 30.f;        // ground floor top
	static constexpr float FloorH = 300.f;   // floor-to-floor
	static constexpr float SlabT = 20.f;
	static constexpr float StairW = 100.f;
	static constexpr float StairRun = 420.f;

	float FloorZ(int32 F) const { return FH + F * FloorH; }
	float TopZ() const { return FH + Floors * FloorH; }
};
