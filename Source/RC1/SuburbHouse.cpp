#include "SuburbHouse.h"

#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/StaticMesh.h"
#include "SlidingWardrobe.h"
#include "SuburbProp.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"


namespace
{
	const FLinearColor White(0.9f, 0.9f, 0.88f);
	const FLinearColor Concrete(0.42f, 0.41f, 0.39f);
	const FLinearColor Wood(0.45f, 0.28f, 0.15f);
	const FLinearColor DarkWood(0.22f, 0.13f, 0.07f);
	const FLinearColor LightWood(0.62f, 0.45f, 0.28f);
	const FLinearColor Steel(0.55f, 0.57f, 0.6f);
	const FLinearColor Black(0.03f, 0.03f, 0.035f);
	const FLinearColor Porcelain(0.92f, 0.93f, 0.95f);
	const FLinearColor Tile(0.75f, 0.78f, 0.8f);
	const FLinearColor Carpet(0.5f, 0.45f, 0.4f);
	const FLinearColor Leaf(0.15f, 0.4f, 0.12f);

	FVector2D Rot90(const FVector2D& V) { return FVector2D(-V.Y, V.X); }
	float YawOf(const FVector2D& Dir) { return FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)); }
	FVector V3(const FVector2D& P, float Z) { return FVector(P.X, P.Y, Z); }
}

ASuburbHouse::ASuburbHouse()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.f;
}

// ---------------------------------------------------------------------------
// Presets. Footprint is [-HW, HW] x [-HD, HD]; front (street) is -Y. Rooms tile each floor.

void ASuburbHouse::LoadPreset()
{
	Rooms.Reset();
	Opens.Reset();
	Floors = 1;
	GarageSide = 0;
	GarageW = 650.f;
	GarageD = 700.f;
	bPorch = false;
	bChimney = false;
	bStairRight = true;
	StairY0 = -300.f;
	Trim = White;
	Paint = FLinearColor(0.85f, 0.82f, 0.76f);

	using R = ERoom;
	using O = EOpen;
	using S = ESide;
	auto Room = [this](float X0, float Y0, float X1, float Y1, ERoom Type, int32 F = 0) { Rooms.Add({ X0, Y0, X1, Y1, Type, F }); };
	auto Open = [this](ESide Side, float Pos, EOpen Kind, int32 F = 0) { Opens.Add({ Side, F, Pos, Kind }); };

	switch (FMath::Clamp(Preset, 0, 9))
	{
	case 0: // Ranch with garage on the right.
		W = 1400.f; D = 1000.f; GarageSide = 1;
		Siding = FLinearColor(0.55f, 0.68f, 0.78f); Roof = FLinearColor(0.2f, 0.22f, 0.26f); DoorColor = FLinearColor(0.6f, 0.08f, 0.06f);
		Room(-700, -500, 100, 0, R::Living); Room(100, -500, 700, 0, R::Laundry);
		Room(-700, 0, -150, 500, R::Bedroom); Room(-150, 0, 200, 500, R::Bath); Room(200, 0, 700, 500, R::Kitchen);
		Open(S::Front, -300, O::Door); Open(S::Right, -250, O::Door); Open(S::Back, 450, O::Sliding); Open(S::Left, 250, O::OpenWindow);
		break;

	case 1: // Two-story colonial with porch.
		W = 1200.f; D = 1000.f; Floors = 2; bPorch = true; bChimney = true; StairY0 = -300.f;
		Siding = FLinearColor(0.88f, 0.84f, 0.7f); Roof = FLinearColor(0.32f, 0.18f, 0.14f); DoorColor = FLinearColor(0.1f, 0.2f, 0.12f);
		Room(300, -500, 600, 500, R::Hall); Room(-600, -500, 300, 0, R::Living); Room(-600, 0, -100, 500, R::Dining); Room(-100, 0, 300, 500, R::Kitchen);
		Room(300, -500, 600, 500, R::Hall, 1); Room(-600, -500, 0, 0, R::Bedroom, 1); Room(0, -500, 300, 0, R::Bath, 1); Room(-600, 0, 300, 500, R::Bedroom, 1);
		Open(S::Front, 400, O::Door); Open(S::Back, 100, O::DoorCat); Open(S::Left, -250, O::OpenWindow);
		break;

	case 2: // Bungalow with porch and a wall cat flap.
		W = 1000.f; D = 900.f; bPorch = true;
		Siding = FLinearColor(0.72f, 0.82f, 0.62f); Roof = FLinearColor(0.42f, 0.2f, 0.12f); DoorColor = FLinearColor(0.9f, 0.75f, 0.2f);
		Room(-500, -450, 100, 0, R::Living); Room(100, -450, 500, 0, R::Bedroom);
		Room(-500, 0, 150, 450, R::Kitchen); Room(150, 0, 500, 450, R::Bath);
		Open(S::Front, -200, O::Door); Open(S::Back, -250, O::DoorCat); Open(S::Right, -250, O::OpenWindow); Open(S::Left, 220, O::CatFlapWall);
		break;

	case 3: // Modern two-story, garage left, sliding door.
		W = 1300.f; D = 1000.f; Floors = 2; GarageSide = -1; GarageD = 750.f; bStairRight = false; StairY0 = -250.f;
		Siding = FLinearColor(0.82f, 0.82f, 0.8f); Roof = FLinearColor(0.12f, 0.12f, 0.13f); DoorColor = FLinearColor(0.15f, 0.15f, 0.16f);
		Trim = FLinearColor(0.15f, 0.15f, 0.16f); Paint = FLinearColor(0.92f, 0.92f, 0.9f);
		Room(-650, -500, -350, 500, R::Hall); Room(-350, -500, 650, 50, R::Living); Room(-350, 50, 250, 500, R::Kitchen); Room(250, 50, 650, 500, R::Dining);
		Room(-650, -500, -350, 500, R::Hall, 1); Room(-350, -500, 200, 0, R::Bedroom, 1); Room(200, -500, 650, 0, R::Office, 1);
		Room(-350, 0, 250, 500, R::Bedroom, 1); Room(250, 0, 650, 500, R::Bath, 1);
		Open(S::Front, -450, O::Door); Open(S::Left, -420, O::Door); Open(S::Back, 450, O::Sliding); Open(S::Back, -50, O::DoorCat); Open(S::Right, -250, O::OpenWindow);
		break;

	case 4: // Small cottage.
		W = 900.f; D = 800.f; bChimney = true;
		Siding = FLinearColor(0.85f, 0.6f, 0.55f); Roof = FLinearColor(0.3f, 0.3f, 0.32f); DoorColor = FLinearColor(0.2f, 0.3f, 0.55f);
		Room(-450, -400, 150, 50, R::Living); Room(150, -400, 450, 50, R::Bedroom); Room(-450, 50, -100, 400, R::Bath); Room(-100, 50, 450, 400, R::Kitchen);
		Open(S::Front, -150, O::Door); Open(S::Back, 200, O::Sliding); Open(S::Right, -150, O::OpenWindow); Open(S::Left, 220, O::CatFlapWall);
		break;

	case 5: // Large two-story with garage right.
		W = 1400.f; D = 1100.f; Floors = 2; GarageSide = 1; GarageW = 700.f; GarageD = 750.f; StairY0 = -280.f; bChimney = true;
		Siding = FLinearColor(0.62f, 0.52f, 0.42f); Roof = FLinearColor(0.25f, 0.15f, 0.1f); DoorColor = FLinearColor(0.92f, 0.92f, 0.9f);
		Room(400, -550, 700, 550, R::Hall); Room(-700, -550, 400, 0, R::Living); Room(-700, 0, -150, 550, R::Dining); Room(-150, 0, 400, 550, R::Kitchen);
		Room(400, -550, 700, 550, R::Hall, 1); Room(-700, -550, -100, 0, R::Bedroom, 1); Room(-100, -550, 400, 0, R::Kids, 1);
		Room(-700, 0, 0, 550, R::Bedroom, 1); Room(0, 0, 400, 550, R::Bath, 1);
		Open(S::Front, 500, O::Door); Open(S::Right, -420, O::Door); Open(S::Back, -400, O::Sliding); Open(S::Back, 150, O::DoorCat); Open(S::Left, -250, O::OpenWindow);
		break;

	case 6: // Ranch with garage left.
		W = 1300.f; D = 900.f; GarageSide = -1; GarageW = 600.f;
		Siding = FLinearColor(0.95f, 0.88f, 0.6f); Roof = FLinearColor(0.35f, 0.33f, 0.3f); DoorColor = FLinearColor(0.35f, 0.18f, 0.08f);
		Room(-650, -450, -300, 0, R::Laundry); Room(-300, -450, 650, 0, R::Living); Room(-650, 0, 0, 450, R::Kitchen);
		Room(0, 0, 400, 450, R::Bedroom); Room(400, 0, 650, 450, R::Bath);
		Open(S::Left, -225, O::Door); Open(S::Front, 150, O::Door); Open(S::Back, -350, O::Sliding); Open(S::Right, 200, O::OpenWindow);
		break;

	case 7: // Narrow two-story with porch.
		W = 900.f; D = 1100.f; Floors = 2; bPorch = true; StairY0 = -300.f;
		Siding = FLinearColor(0.75f, 0.35f, 0.3f); Roof = FLinearColor(0.15f, 0.15f, 0.17f); DoorColor = FLinearColor(0.95f, 0.95f, 0.92f);
		Room(150, -550, 450, 550, R::Hall); Room(-450, -550, 150, 50, R::Living); Room(-450, 50, 150, 550, R::Kitchen);
		Room(150, -550, 450, 550, R::Hall, 1); Room(-450, -550, 150, 0, R::Bedroom, 1); Room(-450, 0, 150, 330, R::Kids, 1); Room(-450, 330, 150, 550, R::Bath, 1);
		Open(S::Front, 250, O::Door); Open(S::Back, -150, O::DoorCat); Open(S::Left, -200, O::OpenWindow);
		break;

	case 8: // Wide ranch with garage right.
		W = 1600.f; D = 900.f; GarageSide = 1;
		Siding = FLinearColor(0.6f, 0.7f, 0.6f); Roof = FLinearColor(0.22f, 0.24f, 0.22f); DoorColor = FLinearColor(0.55f, 0.1f, 0.12f);
		Room(-800, -450, -350, 0, R::Office); Room(-350, -450, 400, 0, R::Living); Room(400, -450, 800, 0, R::Laundry);
		Room(-800, 0, -300, 450, R::Bedroom); Room(-300, 0, 50, 450, R::Bath); Room(50, 0, 800, 450, R::Kitchen);
		Open(S::Front, 0, O::Door); Open(S::Right, -250, O::Door); Open(S::Back, 550, O::Sliding); Open(S::Back, 200, O::DoorCat); Open(S::Left, -200, O::OpenWindow);
		break;

	default: // 9: Two-story with garage left.
		W = 1200.f; D = 1000.f; Floors = 2; GarageSide = -1; bStairRight = false; StairY0 = -260.f;
		Siding = FLinearColor(0.55f, 0.6f, 0.75f); Roof = FLinearColor(0.28f, 0.28f, 0.33f); DoorColor = FLinearColor(0.85f, 0.45f, 0.1f);
		Room(-600, -500, -300, 500, R::Hall); Room(-300, -500, 600, 0, R::Living); Room(-300, 0, 250, 500, R::Kitchen); Room(250, 0, 600, 500, R::Dining);
		Room(-600, -500, -300, 500, R::Hall, 1); Room(-300, -500, 250, 50, R::Bedroom, 1); Room(250, -500, 600, 50, R::Bath, 1); Room(-300, 50, 600, 500, R::Kids, 1);
		Open(S::Front, -400, O::Door); Open(S::Left, -420, O::Door); Open(S::Back, 0, O::DoorCat); Open(S::Back, 420, O::Sliding); Open(S::Right, -250, O::OpenWindow);
		break;
	}
	Accent = DoorColor;
}

// ---------------------------------------------------------------------------
// Geometry helpers

FVector ASuburbHouse::WallPoint(const FWall& Wl, float A, float U, float Z) const
{
	return V3(Wl.Origin + Wl.Dir * A + Wl.In * U, Z);
}

UStaticMeshComponent* ASuburbHouse::WallBox(const FWall& Wl, float A0, float A1, float U0, float U1, float Z0, float Z1, const FLinearColor& Color, bool bCollide, bool bShadow)
{
	if (A1 - A0 < 0.5f || Z1 - Z0 < 0.5f)
	{
		return nullptr;
	}
	const FVector P0 = WallPoint(Wl, A0, U0, Z0);
	const FVector P1 = WallPoint(Wl, A1, U1, Z1);
	return BoxMinMax(P0.ComponentMin(P1), P0.ComponentMax(P1), Color, bCollide, bShadow);
}

USceneComponent* ASuburbHouse::MakePivot(const FVector& Location, const FRotator& Rotation)
{
	USceneComponent* Parent = ActiveParent ? ActiveParent.Get() : Root.Get();
	USceneComponent* Pivot = NewObject<USceneComponent>(this, NAME_None, RF_Transactional);
	Pivot->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Pivot->SetMobility(EComponentMobility::Movable);
	Pivot->SetupAttachment(Parent);
	Pivot->SetRelativeLocationAndRotation(Location, Rotation);
	Pivot->RegisterComponent();
	return Pivot;
}

UBoxComponent* ASuburbHouse::MakeTrigger(const FVector& Center, float Yaw, const FVector& Extent, FName Tag)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this, NAME_None, RF_Transactional);
	Box->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetupAttachment(Root);
	Box->SetRelativeLocationAndRotation(Center, FRotator(0.f, Yaw, 0.f));
	Box->SetBoxExtent(Extent);
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Box->SetGenerateOverlapEvents(true);
	Box->ComponentTags.Add(Tag);
	Box->RegisterComponent();
	return Box;
}

// ---------------------------------------------------------------------------
// Walls and openings

void ASuburbHouse::BuildWall(const FWall& Wl, float Z0, float Z1, TArray<FOpening> Openings)
{
	Openings.Sort([](const FOpening& A, const FOpening& B) { return A.A0 < B.A0; });

	auto Piece = [&](float A0, float A1, float PZ0, float PZ1)
	{
		if (Wl.bExterior)
		{
			WallBox(Wl, A0, A1, 0.f, 4.f, PZ0, PZ1, Wl.Outer, true);
			WallBox(Wl, A0, A1, 4.f, Wl.Thick, PZ0, PZ1, Wl.Inner, true);
		}
		else
		{
			WallBox(Wl, A0, A1, 0.f, Wl.Thick, PZ0, PZ1, Wl.Inner, true);
		}
	};

	float Cursor = 0.f;
	for (const FOpening& O : Openings)
	{
		const float A0 = FMath::Max(O.A0, Cursor);
		const float A1 = FMath::Min(O.A1, Wl.Len);
		if (A0 > Cursor)
		{
			Piece(Cursor, A0, Z0, Z1);
		}
		if (A1 > A0)
		{
			Piece(A0, A1, Z0, FMath::Max(Z0, O.Z0));
			Piece(A0, A1, FMath::Min(Z1, O.Z1), Z1);
		}
		Cursor = FMath::Max(Cursor, A1);
	}
	if (Cursor < Wl.Len)
	{
		Piece(Cursor, Wl.Len, Z0, Z1);
	}

	for (const FOpening& O : Openings)
	{
		BuildOpeningFill(Wl, O);
	}
}

void ASuburbHouse::BuildOpeningFill(const FWall& Wl, const FOpening& O)
{
	const float Th = Wl.Thick;
	// Casing on both faces (not for garage doors, cat flaps or plain doorways' bottoms).
	const bool bCasing = O.Kind != EOpen::CatFlapWall;
	if (bCasing)
	{
		const float C = 7.f;
		const float Z0 = (O.Kind == EOpen::Window || O.Kind == EOpen::OpenWindow) ? O.Z0 - C : O.Z0;
		for (int32 Face = 0; Face < 2; ++Face)
		{
			const float U0 = Face == 0 ? -2.f : Th;
			const float U1 = Face == 0 ? 0.f : Th + 2.f;
			WallBox(Wl, O.A0 - C, O.A0, U0, U1, Z0, O.Z1 + C, Trim, false, false);
			WallBox(Wl, O.A1, O.A1 + C, U0, U1, Z0, O.Z1 + C, Trim, false, false);
			WallBox(Wl, O.A0 - C, O.A1 + C, U0, U1, O.Z1, O.Z1 + C, Trim, false, false);
		}
		// Jamb lining inside the opening.
		WallBox(Wl, O.A0, O.A0 + 2.f, 0.f, Th, O.Z0, O.Z1, Trim, false, false);
		WallBox(Wl, O.A1 - 2.f, O.A1, 0.f, Th, O.Z0, O.Z1, Trim, false, false);
		WallBox(Wl, O.A0, O.A1, 0.f, Th, O.Z1 - 2.f, O.Z1, Trim, false, false);
	}

	switch (O.Kind)
	{
	case EOpen::Door:
		BuildHingedDoor(Wl, O, false, DoorColor, TEXT("door"));
		break;
	case EOpen::DoorCat:
		BuildHingedDoor(Wl, O, true, DoorColor, TEXT("door"));
		break;
	case EOpen::InnerDoor:
		BuildHingedDoor(Wl, O, false, FLinearColor(0.93f, 0.92f, 0.88f), TEXT("door"));
		break;
	case EOpen::Sliding:
		BuildSlidingDoor(Wl, O);
		break;
	case EOpen::GarageDoor:
		BuildGarageDoor(Wl, O);
		break;
	case EOpen::Window:
		BuildWindow(Wl, O, false);
		break;
	case EOpen::OpenWindow:
		BuildWindow(Wl, O, true);
		break;
	case EOpen::CatFlapWall:
	{
		const float A = (O.A0 + O.A1) * 0.5f;
		// Plastic frame around the hole on both faces.
		for (int32 Face = 0; Face < 2; ++Face)
		{
			const float U0 = Face == 0 ? -2.f : Th;
			const float U1 = Face == 0 ? 0.f : Th + 2.f;
			WallBox(Wl, O.A0 - 5.f, O.A0, U0, U1, O.Z0, O.Z1 + 5.f, White, false, false);
			WallBox(Wl, O.A1, O.A1 + 5.f, U0, U1, O.Z0, O.Z1 + 5.f, White, false, false);
			WallBox(Wl, O.A0 - 5.f, O.A1 + 5.f, U0, U1, O.Z1, O.Z1 + 5.f, White, false, false);
		}
		const FVector2D LocalY = Rot90(Wl.Dir);
		const float InSign = FVector2D::DotProduct(Wl.In, LocalY) >= 0.f ? 1.f : -1.f;
		TObjectPtr<USceneComponent> Saved = ActiveParent;
		ActiveParent = nullptr;
		USceneComponent* Pivot = MakePivot(WallPoint(Wl, A, Th * 0.5f, O.Z1), FRotator(0.f, YawOf(Wl.Dir), 0.f));
		ActiveParent = Pivot;
		AddPart(CubeMesh, FVector(0.f, 0.f, -(O.Z1 - O.Z0) * 0.5f), FVector(O.A1 - O.A0 - 4.f, 2.f, O.Z1 - O.Z0 - 3.f), FLinearColor(0.5f, 0.55f, 0.6f), FRotator::ZeroRotator, false, false);
		ActiveParent = Saved;
		FHouseDoor Door;
		Door.Kind = EHouseDoorKind::CatFlap;
		Door.Pivot = Pivot;
		Door.ClosedLocation = Pivot->GetRelativeLocation();
		Door.ClosedRotation = Pivot->GetRelativeRotation();
		Door.InSign = InSign;
		Door.Trigger = MakeTrigger(WallPoint(Wl, A, Th * 0.5f, O.Z0 + 40.f), YawOf(Wl.Dir), FVector(70.f, 110.f, 60.f), HintTag);
		Door.PromptLocal = WallPoint(Wl, A, -10.f, O.Z1 + 35.f);
		Door.Label = TEXT("Cat flap   [C] crawl");
		Doors.Add(Door);
		// Little step on the outside so the flap is easy to reach.
		if (O.Z0 > 5.f)
		{
			const FVector S0 = WallPoint(Wl, O.A0 - 10.f, -45.f, 0.f);
			const FVector S1 = WallPoint(Wl, O.A1 + 10.f, 0.f, O.Z0 * 0.5f);
			BoxMinMax(S0.ComponentMin(S1), S0.ComponentMax(S1), Concrete, true, false);
		}
		break;
	}
	default:
		break;
	}
}

void ASuburbHouse::BuildHingedDoor(const FWall& Wl, const FOpening& O, bool bCatFlap, const FLinearColor& Color, const FString& Label)
{
	const float Width = O.A1 - O.A0;
	const float Height = O.Z1 - O.Z0;
	const FVector2D LocalY = Rot90(Wl.Dir);
	const float InSign = FVector2D::DotProduct(Wl.In, LocalY) >= 0.f ? 1.f : -1.f;

	TObjectPtr<USceneComponent> Saved = ActiveParent;
	ActiveParent = nullptr;
	USceneComponent* Pivot = MakePivot(WallPoint(Wl, O.A0 + 1.f, Wl.Thick * 0.5f, O.Z0 + 1.f), FRotator(0.f, YawOf(Wl.Dir), 0.f));
	ActiveParent = Pivot;

	const float PW = Width - 3.f;
	const float PH = Height - 3.f;
	const float PT2 = 4.5f;
	auto Panel = [&](float X0, float X1, float Z0, float Z1)
	{
		if (X1 - X0 > 0.5f && Z1 - Z0 > 0.5f)
		{
			AddPart(CubeMesh, FVector((X0 + X1) * 0.5f, 0.f, (Z0 + Z1) * 0.5f), FVector(X1 - X0, PT2, Z1 - Z0), Color, FRotator::ZeroRotator, true, true);
		}
	};
	const float HoleW = 46.f, HoleZ0 = 5.f, HoleZ1 = 60.f;
	const float HC = PW * 0.5f;
	if (bCatFlap)
	{
		Panel(0.f, HC - HoleW * 0.5f, 0.f, PH);
		Panel(HC + HoleW * 0.5f, PW, 0.f, PH);
		Panel(HC - HoleW * 0.5f, HC + HoleW * 0.5f, 0.f, HoleZ0);
		Panel(HC - HoleW * 0.5f, HC + HoleW * 0.5f, HoleZ1, PH);
		// Flap frame.
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			AddPart(CubeMesh, FVector(HC, Side * 3.f, HoleZ1 + 2.f), FVector(HoleW + 8.f, 1.5f, 4.f), White, FRotator::ZeroRotator, false, false);
			AddPart(CubeMesh, FVector(HC - HoleW * 0.5f - 2.f, Side * 3.f, (HoleZ0 + HoleZ1) * 0.5f), FVector(4.f, 1.5f, HoleZ1 - HoleZ0), White, FRotator::ZeroRotator, false, false);
			AddPart(CubeMesh, FVector(HC + HoleW * 0.5f + 2.f, Side * 3.f, (HoleZ0 + HoleZ1) * 0.5f), FVector(4.f, 1.5f, HoleZ1 - HoleZ0), White, FRotator::ZeroRotator, false, false);
		}
	}
	else
	{
		Panel(0.f, PW, 0.f, PH);
	}
	// Decorative inset panels and knobs.
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		AddPart(CubeMesh, FVector(PW * 0.5f, Side * 2.6f, PH * 0.72f), FVector(PW * 0.6f, 1.f, PH * 0.3f), Color * 0.82f, FRotator::ZeroRotator, false, false);
		AddPart(SphereMesh, FVector(PW - 9.f, Side * 5.f, 100.f), FVector(6.f, 6.f, 6.f), FLinearColor(0.75f, 0.6f, 0.25f), FRotator::ZeroRotator, false, false);
	}

	FHouseDoor Door;
	Door.Kind = EHouseDoorKind::Hinged;
	Door.Pivot = Pivot;
	Door.ClosedLocation = Pivot->GetRelativeLocation();
	Door.ClosedRotation = Pivot->GetRelativeRotation();
	Door.InSign = InSign;
	Door.Label = Label;
	const float AC = (O.A0 + O.A1) * 0.5f;
	Door.Trigger = MakeTrigger(WallPoint(Wl, AC, Wl.Thick * 0.5f, O.Z0 + 90.f), YawOf(Wl.Dir), FVector(Width * 0.5f + 20.f, 120.f, 95.f), InteractTag);
	Door.PromptLocal = WallPoint(Wl, AC, Wl.Thick * 0.5f, O.Z1 + 30.f);
	Doors.Add(Door);

	if (bCatFlap)
	{
		// Flap hangs from the top of the hole, inside the door's frame.
		USceneComponent* Flap = MakePivot(FVector(HC, 0.f, HoleZ1), FRotator::ZeroRotator);
		ActiveParent = Flap;
		AddPart(CubeMesh, FVector(0.f, 0.f, -(HoleZ1 - HoleZ0) * 0.5f), FVector(HoleW - 3.f, 2.f, HoleZ1 - HoleZ0 - 2.f), FLinearColor(0.5f, 0.55f, 0.6f), FRotator::ZeroRotator, false, false);
		FHouseDoor Cat;
		Cat.Kind = EHouseDoorKind::CatFlap;
		Cat.Pivot = Flap;
		Cat.ClosedLocation = Flap->GetRelativeLocation();
		Cat.ClosedRotation = Flap->GetRelativeRotation();
		Cat.InSign = InSign;
		const float FA = O.A0 + 1.f + HC;
		Cat.Trigger = MakeTrigger(WallPoint(Wl, FA, Wl.Thick * 0.5f, O.Z0 + 35.f), YawOf(Wl.Dir), FVector(60.f, 110.f, 45.f), HintTag);
		Cat.PromptLocal = WallPoint(Wl, FA, Wl.Thick * 0.5f, O.Z0 + HoleZ1 + 30.f);
		Cat.Label = TEXT("Cat flap   [C] crawl");
		Doors.Add(Cat);
	}
	ActiveParent = Saved;
}

void ASuburbHouse::BuildSlidingDoor(const FWall& Wl, const FOpening& O)
{
	const float Width = O.A1 - O.A0;
	const float Height = O.Z1 - O.Z0;
	const float Half = Width * 0.5f;
	const FLinearColor Frame(0.85f, 0.85f, 0.85f);
	const float Yaw = YawOf(Wl.Dir);
	const FVector2D LocalY = Rot90(Wl.Dir);
	const float InSign = FVector2D::DotProduct(Wl.In, LocalY) >= 0.f ? 1.f : -1.f;

	// Track.
	WallBox(Wl, O.A0, O.A1, 0.f, Wl.Thick, O.Z0, O.Z0 + 2.f, Steel, true, false);

	auto Pane = [&](float X0, float X1)
	{
		UStaticMeshComponent* Glass = AddPart(CubeMesh, FVector((X0 + X1) * 0.5f, 0.f, Height * 0.5f), FVector(X1 - X0 - 8.f, 1.5f, Height - 10.f), Frame, FRotator::ZeroRotator, true, false);
		Glass->SetMaterial(0, GetGlassMaterial());
		AddPart(CubeMesh, FVector(X0 + 3.f, 0.f, Height * 0.5f), FVector(6.f, 4.f, Height - 2.f), Frame, FRotator::ZeroRotator, true, false);
		AddPart(CubeMesh, FVector(X1 - 3.f, 0.f, Height * 0.5f), FVector(6.f, 4.f, Height - 2.f), Frame, FRotator::ZeroRotator, true, false);
		AddPart(CubeMesh, FVector((X0 + X1) * 0.5f, 0.f, 4.f), FVector(X1 - X0, 4.f, 8.f), Frame, FRotator::ZeroRotator, true, false);
		AddPart(CubeMesh, FVector((X0 + X1) * 0.5f, 0.f, Height - 3.f), FVector(X1 - X0, 4.f, 6.f), Frame, FRotator::ZeroRotator, true, false);
	};

	TObjectPtr<USceneComponent> Saved = ActiveParent;
	ActiveParent = nullptr;
	// Fixed pane on the outer track (static parts placed via a fixed pivot for simplicity).
	USceneComponent* Fixed = MakePivot(WallPoint(Wl, O.A0, Wl.Thick * 0.3f, O.Z0 + 2.f), FRotator(0.f, Yaw, 0.f));
	ActiveParent = Fixed;
	Pane(0.f, Half + 4.f);
	ActiveParent = nullptr;
	USceneComponent* Slider = MakePivot(WallPoint(Wl, O.A0 + Half - 4.f, Wl.Thick * 0.7f, O.Z0 + 2.f), FRotator(0.f, Yaw, 0.f));
	ActiveParent = Slider;
	Pane(0.f, Half + 4.f);
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		AddPart(CubeMesh, FVector(14.f, Side * 4.f, 100.f), FVector(3.f, 3.f, 30.f), Black, FRotator::ZeroRotator, false, false);
	}
	ActiveParent = Saved;

	FHouseDoor Door;
	Door.Kind = EHouseDoorKind::Sliding;
	Door.Pivot = Slider;
	Door.ClosedLocation = Slider->GetRelativeLocation();
	Door.ClosedRotation = Slider->GetRelativeRotation();
	Door.InSign = InSign;
	Door.Travel = Half - 12.f;
	Door.Label = TEXT("sliding door");
	const float AC = (O.A0 + O.A1) * 0.5f;
	Door.Trigger = MakeTrigger(WallPoint(Wl, AC, Wl.Thick * 0.5f, O.Z0 + 90.f), Yaw, FVector(Half + 20.f, 120.f, 95.f), InteractTag);
	Door.PromptLocal = WallPoint(Wl, AC, Wl.Thick * 0.5f, O.Z1 + 30.f);
	Doors.Add(Door);
}

void ASuburbHouse::BuildGarageDoor(const FWall& Wl, const FOpening& O)
{
	const float Width = O.A1 - O.A0;
	const float Height = O.Z1 - O.Z0;
	const FVector2D LocalY = Rot90(Wl.Dir);
	const float InSign = FVector2D::DotProduct(Wl.In, LocalY) >= 0.f ? 1.f : -1.f;
	const float AC = (O.A0 + O.A1) * 0.5f;

	TObjectPtr<USceneComponent> Saved = ActiveParent;
	ActiveParent = nullptr;
	USceneComponent* Pivot = MakePivot(WallPoint(Wl, AC, Wl.Thick + 4.f, O.Z1), FRotator(0.f, YawOf(Wl.Dir), 0.f));
	ActiveParent = Pivot;
	// Sectional door: hinged sections with raised panels, each its own part so it can follow the track
	// (up the opening, round a bend, then along under the ceiling).
	const int32 Sections = 5;
	const float SH = Height / Sections;
	const int32 PanelsAcross = FMath::Max(3, FMath::RoundToInt(Width / 110.f));
	TArray<USceneComponent*> Parts;
	for (int32 i = 0; i < Sections; ++i)
	{
		const float ZC = -Height + SH * (i + 0.5f);
		USceneComponent* Sec = MakePivot(FVector(0.f, 0.f, ZC), FRotator::ZeroRotator);
		ActiveParent = Sec;
		AddPart(CubeMesh, FVector::ZeroVector, FVector(Width - 4.f, 4.f, SH - 1.2f), White, FRotator::ZeroRotator, true, true);
		for (int32 k = 0; k < PanelsAcross; ++k)
		{
			const float X = -Width * 0.5f + Width * (k + 0.5f) / PanelsAcross;
			AddPart(CubeMesh, FVector(X, -InSign * 2.5f, 0.f), FVector(Width / PanelsAcross - 22.f, 1.5f, SH - 18.f), FLinearColor(0.82f, 0.8f, 0.74f), FRotator::ZeroRotator, false, false);
		}
		if (i == 0)
		{
			AddPart(CubeMesh, FVector(0.f, -InSign * 4.f, -SH * 0.5f + 25.f), FVector(30.f, 2.f, 4.f), Black, FRotator::ZeroRotator, false, false);
		}
		ActiveParent = Pivot;
		Parts.Add(Sec);
	}
	ActiveParent = Saved;

	FHouseDoor Door;
	Door.Kind = EHouseDoorKind::Garage;
	Door.Pivot = Pivot;
	Door.ClosedLocation = Pivot->GetRelativeLocation();
	Door.ClosedRotation = Pivot->GetRelativeRotation();
	Door.InSign = InSign;
	Door.Label = TEXT("garage");
	Door.OpenHeight = Height - 10.f;
	for (USceneComponent* P : Parts)
	{
		Door.Parts.Add(P);
		Door.PartClosed.Add(P->GetRelativeLocation());
	}
	Door.Trigger = MakeTrigger(WallPoint(Wl, AC, Wl.Thick * 0.5f, O.Z0 + 90.f), YawOf(Wl.Dir), FVector(Width * 0.5f + 20.f, 150.f, 95.f), InteractTag);
	Door.PromptLocal = WallPoint(Wl, AC, -20.f, O.Z0 + 140.f);
	Doors.Add(Door);
}

void ASuburbHouse::BuildWindow(const FWall& Wl, const FOpening& O, bool bOpen)
{
	const float Th = Wl.Thick;
	// Sills.
	WallBox(Wl, O.A0 - 12.f, O.A1 + 12.f, -10.f, Th * 0.5f, O.Z0 - 5.f, O.Z0, Trim, true, false);
	WallBox(Wl, O.A0 - 6.f, O.A1 + 6.f, Th * 0.5f, Th + 6.f, O.Z0 - 4.f, O.Z0, Trim, true, false);

	const float AC = (O.A0 + O.A1) * 0.5f;
	if (!bOpen)
	{
		UStaticMeshComponent* Glass = WallBox(Wl, O.A0, O.A1, Th * 0.5f - 1.f, Th * 0.5f + 1.f, O.Z0, O.Z1, White, true, false);
		if (Glass)
		{
			Glass->SetMaterial(0, GetGlassMaterial());
		}
		WallBox(Wl, AC - 2.5f, AC + 2.5f, Th * 0.5f - 2.f, Th * 0.5f + 2.f, O.Z0, O.Z1, Trim, false, false);
		const float ZM = (O.Z0 + O.Z1) * 0.5f;
		WallBox(Wl, O.A0, O.A1, Th * 0.5f - 2.f, Th * 0.5f + 2.f, ZM - 2.5f, ZM + 2.5f, Trim, false, false);
		// Curtains inside.
		const FLinearColor Curtain = Accent * 0.4f + FLinearColor(0.55f, 0.52f, 0.48f);
		WallBox(Wl, O.A0 - 14.f, O.A0 + 10.f, Th + 4.f, Th + 7.f, O.Z0 - 10.f, O.Z1 + 12.f, Curtain, false, false);
		WallBox(Wl, O.A1 - 10.f, O.A1 + 14.f, Th + 4.f, Th + 7.f, O.Z0 - 10.f, O.Z1 + 12.f, Curtain, false, false);
		return;
	}

	// Open casement: the pane swings out on its left hinge.
	const FVector2D LocalY = Rot90(Wl.Dir);
	const float OutSign = FVector2D::DotProduct(-Wl.In, LocalY) >= 0.f ? 1.f : -1.f;
	const float PaneYaw = YawOf(Wl.Dir) + OutSign * 70.f;
	const float PW = O.A1 - O.A0;
	const FVector Hinge = WallPoint(Wl, O.A0, 0.f, O.Z0);
	const FRotator PR(0.f, PaneYaw, 0.f);
	UStaticMeshComponent* Glass = AddPart(CubeMesh, Hinge + PR.RotateVector(FVector(PW * 0.5f, 0.f, (O.Z1 - O.Z0) * 0.5f)), FVector(PW - 8.f, 1.5f, O.Z1 - O.Z0 - 8.f), White, PR, false, false);
	Glass->SetMaterial(0, GetGlassMaterial());
	AddPart(CubeMesh, Hinge + PR.RotateVector(FVector(PW - 3.f, 0.f, (O.Z1 - O.Z0) * 0.5f)), FVector(6.f, 4.f, O.Z1 - O.Z0), Trim, PR, false, false);
	AddPart(CubeMesh, Hinge + PR.RotateVector(FVector(PW * 0.5f, 0.f, 3.f)), FVector(PW, 4.f, 6.f), Trim, PR, false, false);
	AddPart(CubeMesh, Hinge + PR.RotateVector(FVector(PW * 0.5f, 0.f, O.Z1 - O.Z0 - 3.f)), FVector(PW, 4.f, 6.f), Trim, PR, false, false);

	// A trash can underneath to climb on.
	TrashCan(WallPoint(Wl, AC + 10.f, -45.f, 0.f), FLinearColor(0.15f, 0.2f, 0.35f));

	FHouseDoor Hint;
	Hint.Kind = EHouseDoorKind::Hint;
	Hint.Trigger = MakeTrigger(WallPoint(Wl, AC, Th * 0.5f, O.Z0), YawOf(Wl.Dir), FVector(PW * 0.5f + 30.f, 140.f, 140.f), HintTag);
	Hint.PromptLocal = WallPoint(Wl, AC, -10.f, O.Z1 + 30.f);
	Hint.Label = TEXT("Open window   jump in");
	Doors.Add(Hint);
}

// ---------------------------------------------------------------------------
// Main build

void ASuburbHouse::BuildParts()
{
	LoadPreset();
	CouchMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/StarterContent/Props/SM_Couch.SM_Couch"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	ChairMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/StarterContent/Props/SM_Chair.SM_Chair"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	LampMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/StarterContent/Props/SM_Lamp_Ceiling.SM_Lamp_Ceiling"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	HW = W * 0.5f;
	HD = D * 0.5f;
	Rng.Initialize(Preset * 7919 + 13);
	Doors.Reset();
	PropSpots.Reset();
	DoorSegs.Reset();

	const float IX = HW - T;
	const float IY = HD - T;

	// Back wings (L / U footprints).
	WingSpans.Reset();
	{
		const float WW = FMath::Clamp(W * 0.32f, 400.f, 500.f);
		const FVector2D LeftSpan(-HW, -HW + WW), RightSpan(HW - WW, HW);
		if (Shape == 1)
		{
			WingSpans.Add(GarageSide > 0 ? LeftSpan : RightSpan);
		}
		else if (Shape == 2)
		{
			WingSpans.Add(LeftSpan);
			WingSpans.Add(RightSpan);
		}
	}

	// Foundation and slabs.
	BoxMinMax(FVector(-HW, -HD, 0.f), FVector(HW, HD, FH), Concrete, true, false);
	const float SX0 = bStairRight ? IX - StairW : -IX;
	const float SX1 = bStairRight ? IX : -IX + StairW;
	const float SY0 = StairY0;
	const float SY1 = StairY0 + StairRun - 28.f;
	for (int32 F = 1; F <= Floors; ++F)
	{
		const float Z1 = FloorZ(F);
		const float Z0 = Z1 - SlabT;
		if (F < Floors)
		{
			// Floor with the stair hole.
			BoxMinMax(FVector(-IX, -IY, Z0), FVector(IX, SY0, Z1), Concrete, true, false);
			BoxMinMax(FVector(-IX, SY1, Z0), FVector(IX, IY, Z1), Concrete, true, false);
			if (bStairRight)
			{
				BoxMinMax(FVector(-IX, SY0, Z0), FVector(SX0, SY1, Z1), Concrete, true, false);
			}
			else
			{
				BoxMinMax(FVector(SX1, SY0, Z0), FVector(IX, SY1, Z1), Concrete, true, false);
			}
			// Ceiling paint below, with the same hole.
			BoxMinMax(FVector(-IX, -IY, Z0 - 1.f), FVector(IX, SY0, Z0), White, false, false);
			BoxMinMax(FVector(-IX, SY1, Z0 - 1.f), FVector(IX, IY, Z0), White, false, false);
			BoxMinMax(bStairRight ? FVector(-IX, SY0, Z0 - 1.f) : FVector(SX1, SY0, Z0 - 1.f), bStairRight ? FVector(SX0, SY1, Z0) : FVector(IX, SY1, Z0), White, false, false);
		}
		else
		{
			BoxMinMax(FVector(-IX, -IY, Z0), FVector(IX, IY, Z1), Concrete, true, false);
			BoxMinMax(FVector(-IX, -IY, Z0 - 1.f), FVector(IX, IY, Z0), White, false, false);
		}
	}

	// Exterior walls.
	FWall Walls[4];
	Walls[(int32)ESide::Front] = { FVector2D(-HW, -HD), FVector2D(1, 0), FVector2D(0, 1), W, T, true, Siding, Paint };
	Walls[(int32)ESide::Back] = { FVector2D(-HW, HD), FVector2D(1, 0), FVector2D(0, -1), W, T, true, Siding, Paint };
	Walls[(int32)ESide::Left] = { FVector2D(-HW, -HD + T), FVector2D(0, 1), FVector2D(1, 0), D - 2.f * T, T, true, Siding, Paint };
	Walls[(int32)ESide::Right] = { FVector2D(HW, -HD + T), FVector2D(0, 1), FVector2D(-1, 0), D - 2.f * T, T, true, Siding, Paint };
	auto AlongOf = [this](ESide Side, float Pos) { return (Side == ESide::Front || Side == ESide::Back) ? Pos + HW : Pos + HD - T; };

	auto OpenSize = [](EOpen Kind, float& OutW, float& OutZ0, float& OutZ1)
	{
		switch (Kind)
		{
		case EOpen::Door: case EOpen::DoorCat: OutW = 95.f; OutZ0 = 0.f; OutZ1 = 212.f; break;
		case EOpen::Sliding: OutW = 190.f; OutZ0 = 0.f; OutZ1 = 215.f; break;
		case EOpen::OpenWindow: OutW = 110.f; OutZ0 = 80.f; OutZ1 = 225.f; break;
		case EOpen::CatFlapWall: OutW = 50.f; OutZ0 = 0.f; OutZ1 = 58.f; break;
		case EOpen::Window: OutW = 110.f; OutZ0 = 90.f; OutZ1 = 220.f; break;
		case EOpen::InnerDoor: case EOpen::Doorway: OutW = 88.f; OutZ0 = 0.f; OutZ1 = 210.f; break;
		default: OutW = 100.f; OutZ0 = 0.f; OutZ1 = 200.f; break;
		}
	};

	TArray<FOpening> WallOpenings[4][2];
	// Wide doorway from the house into each back wing.
	for (const FVector2D& Span : WingSpans)
	{
		const float A = AlongOf(ESide::Back, (Span.X + Span.Y) * 0.5f);
		WallOpenings[(int32)ESide::Back][0].Add({ A - 60.f, A + 60.f, FloorZ(0), FloorZ(0) + 212.f, EOpen::Doorway });
		const FWall& Wl = Walls[(int32)ESide::Back];
		DoorSegs.Add({ 0, Wl.Origin + Wl.Dir * (A - 60.f), Wl.Origin + Wl.Dir * (A + 60.f), true });
	}
	for (const FOpenSpec& S : Opens)
	{
		if (S.Side == ESide::Back && S.Floor == 0 && InWing(S.Pos, 100.f))
		{
			continue; // that wall is inside a wing now
		}
		float OW, OZ0, OZ1;
		OpenSize(S.Kind, OW, OZ0, OZ1);
		const float A = AlongOf(S.Side, S.Pos);
		const float Z = FloorZ(S.Floor);
		WallOpenings[(int32)S.Side][S.Floor].Add({ A - OW * 0.5f, A + OW * 0.5f, Z + OZ0, Z + OZ1, S.Kind });
		const FWall& Wl = Walls[(int32)S.Side];
		const bool bDoorLike = S.Kind != EOpen::OpenWindow;
		DoorSegs.Add({ S.Floor, Wl.Origin + Wl.Dir * (A - OW * 0.5f), Wl.Origin + Wl.Dir * (A + OW * 0.5f), bDoorLike });

		// Steps / decks outside floor-level doors.
		if (S.Kind == EOpen::Door || S.Kind == EOpen::DoorCat || S.Kind == EOpen::Sliding)
		{
			const bool bFrontDoor = S.Side == ESide::Front && bPorch;
			const bool bIntoGarage = (S.Side == ESide::Left && GarageSide < 0) || (S.Side == ESide::Right && GarageSide > 0);
			if (S.Floor == 0 && !bFrontDoor)
			{
				if (bIntoGarage)
				{
					continue;
				}
				if (S.Kind == EOpen::Sliding)
				{
					const FVector P0 = WallPoint(Wl, A - 220.f, -260.f, 0.f);
					const FVector P1 = WallPoint(Wl, A + 220.f, 0.f, 18.f);
					BoxMinMax(P0.ComponentMin(P1), P0.ComponentMax(P1), LightWood, true, false);
					// Patio chairs.
					for (int32 k = -1; k <= 1; k += 2)
					{
						const FVector C = WallPoint(Wl, A + k * 150.f, -150.f, 18.f);
						Box(C, FVector(55.f, 55.f, 40.f), White, true, false);
						Box(C + FVector(0, 0, 40.f), FVector(8.f, 8.f, 2.f), White, false, false);
					}
				}
				else
				{
					const FVector P0 = WallPoint(Wl, A - 75.f, -70.f, 0.f);
					const FVector P1 = WallPoint(Wl, A + 75.f, 0.f, 15.f);
					BoxMinMax(P0.ComponentMin(P1), P0.ComponentMax(P1), Concrete, true, false);
				}
			}
		}
	}

	// Automatic windows: one or two per exterior room edge.
	for (const FRoom& Rm : Rooms)
	{
		struct FEdge { ESide Side; float P0, P1; bool bOn; };
		const FEdge Edges[] = {
			{ ESide::Front, Rm.X0, Rm.X1, Rm.Y0 <= -HD + 1.f },
			{ ESide::Back, Rm.X0, Rm.X1, Rm.Y1 >= HD - 1.f },
			{ ESide::Left, Rm.Y0, Rm.Y1, Rm.X0 <= -HW + 1.f },
			{ ESide::Right, Rm.Y0, Rm.Y1, Rm.X1 >= HW - 1.f } };
		for (const FEdge& E : Edges)
		{
			if (!E.bOn)
			{
				continue;
			}
			const bool bSide = E.Side == ESide::Left || E.Side == ESide::Right;
			const float Lim = bSide ? IY : IX;
			const float P0 = FMath::Max(E.P0, -Lim), P1 = FMath::Min(E.P1, Lim);
			const float Len = P1 - P0;
			if (Len < 200.f)
			{
				continue;
			}
			TArray<float> Centers;
			if (Len > 560.f)
			{
				Centers = { P0 + Len * 0.25f, P0 + Len * 0.75f };
			}
			else
			{
				Centers = { (P0 + P1) * 0.5f };
			}
			for (const float C : Centers)
			{
				// Back wall behind a wing.
				if (Rm.Floor == 0 && E.Side == ESide::Back && InWing(C, 60.f))
				{
					continue;
				}
				// Garage covers the ground floor of this side wall.
				if (Rm.Floor == 0 && bSide && ((E.Side == ESide::Left && GarageSide < 0) || (E.Side == ESide::Right && GarageSide > 0)) && C < -HD + GarageD + 60.f)
				{
					continue;
				}
				// Stairs run along this wall.
				if (bSide && ((E.Side == ESide::Right) == bStairRight) && Floors > 1 && Rm.Type == ERoom::Hall)
				{
					continue;
				}
				const float A = AlongOf(E.Side, C);
				bool bClear = true;
				for (const FOpening& Ex : WallOpenings[(int32)E.Side][Rm.Floor])
				{
					if (A + 55.f + 45.f > Ex.A0 && A - 55.f - 45.f < Ex.A1)
					{
						bClear = false;
					}
				}
				if (!bClear)
				{
					continue;
				}
				// Porch roof blocks the upstairs front windows less than a gable would; keep them.
				const float Z = FloorZ(Rm.Floor);
				WallOpenings[(int32)E.Side][Rm.Floor].Add({ A - 55.f, A + 55.f, Z + 90.f, Z + 220.f, EOpen::Window });
				const FWall& Wl = Walls[(int32)E.Side];
				DoorSegs.Add({ Rm.Floor, Wl.Origin + Wl.Dir * (A - 55.f), Wl.Origin + Wl.Dir * (A + 55.f), false });
			}
		}
	}

	for (int32 S = 0; S < 4; ++S)
	{
		for (int32 F = 0; F < Floors; ++F)
		{
			const float Z0 = F == 0 ? 0.f : FloorZ(F) - SlabT;
			const float Z1 = F == Floors - 1 ? TopZ() : FloorZ(F + 1) - SlabT;
			BuildWall(Walls[S], Z0, Z1, WallOpenings[S][F]);
		}
	}
	// Corner trim boards and a band at the top.
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			Box(FVector(SX * (HW - 5.f), SY * (HD - 5.f), 0.f), FVector(14.f, 14.f, TopZ()), Trim, false, false);
		}
	}
	BoxMinMax(FVector(-HW - 3.f, -HD - 3.f, FH - 2.f), FVector(HW + 3.f, -HD + 1.f, FH + 3.f), Trim, false, false);

	// Partitions between rooms of the same floor.
	auto IsPrivate = [](ERoom R) { return R == ERoom::Bedroom || R == ERoom::Bath || R == ERoom::Kids || R == ERoom::Office; };
	for (int32 i = 0; i < Rooms.Num(); ++i)
	{
		for (int32 j = i + 1; j < Rooms.Num(); ++j)
		{
			const FRoom& A = Rooms[i];
			const FRoom& B = Rooms[j];
			if (A.Floor != B.Floor)
			{
				continue;
			}
			const float Z0 = FloorZ(A.Floor);
			const float Z1 = FloorZ(A.Floor + 1) - SlabT;
			const EOpen DoorKind = (IsPrivate(A.Type) || IsPrivate(B.Type)) ? EOpen::InnerDoor : EOpen::Doorway;
			FWall Wl;
			Wl.Thick = PT;
			Wl.bExterior = false;
			Wl.Inner = Paint;
			Wl.Outer = Paint;
			bool bFound = false;
			float L0 = 0.f, L1 = 0.f;
			if (FMath::IsNearlyEqual(A.X1, B.X0, 1.f) || FMath::IsNearlyEqual(A.X0, B.X1, 1.f))
			{
				const float X = FMath::IsNearlyEqual(A.X1, B.X0, 1.f) ? A.X1 : A.X0;
				L0 = FMath::Max3(A.Y0, B.Y0, -IY);
				L1 = FMath::Min3(A.Y1, B.Y1, IY);
				Wl.Origin = FVector2D(X - PT * 0.5f, L0);
				Wl.Dir = FVector2D(0, 1);
				Wl.In = FVector2D(1, 0);
				bFound = L1 - L0 > 1.f;
			}
			else if (FMath::IsNearlyEqual(A.Y1, B.Y0, 1.f) || FMath::IsNearlyEqual(A.Y0, B.Y1, 1.f))
			{
				const float Y = FMath::IsNearlyEqual(A.Y1, B.Y0, 1.f) ? A.Y1 : A.Y0;
				L0 = FMath::Max3(A.X0, B.X0, -IX);
				L1 = FMath::Min3(A.X1, B.X1, IX);
				Wl.Origin = FVector2D(L0, Y - PT * 0.5f);
				Wl.Dir = FVector2D(1, 0);
				Wl.In = FVector2D(0, 1);
				bFound = L1 - L0 > 1.f;
			}
			if (!bFound)
			{
				continue;
			}
			Wl.Len = L1 - L0;
			TArray<FOpening> Ops;
			if (Wl.Len >= 130.f)
			{
				float C = Wl.Len * 0.5f;
				// Keep doorways off the stair hole on upper floors.
				const FVector2D Mid = Wl.Origin + Wl.Dir * C;
				if (Floors > 1 && Wl.Dir.X > 0.5f && Mid.X > SX0 - 60.f && Mid.X < SX1 + 60.f)
				{
					C = bStairRight ? FMath::Max(50.f, (SX0 - 80.f) - L0) : FMath::Min(Wl.Len - 50.f, (SX1 + 80.f) - L0);
				}
				Ops.Add({ C - 44.f, C + 44.f, Z0, Z0 + 210.f, DoorKind });
				DoorSegs.Add({ A.Floor, Wl.Origin + Wl.Dir * (C - 44.f) + Wl.In * PT * 0.5f, Wl.Origin + Wl.Dir * (C + 44.f) + Wl.In * PT * 0.5f, true });
			}
			BuildWall(Wl, Z0, Z1, Ops);
		}
	}

	// Stairs.
	if (Floors > 1)
	{
		BuildStairs(0);
	}

	// Rooms: floor finish, ceiling lamp and furniture.
	for (const FRoom& Rm : Rooms)
	{
		FRoomCtx Ctx;
		const float X0 = Rm.X0 <= -HW + 1.f ? -IX : Rm.X0 + PT * 0.5f;
		const float X1 = Rm.X1 >= HW - 1.f ? IX : Rm.X1 - PT * 0.5f;
		const float Y0 = Rm.Y0 <= -HD + 1.f ? -IY : Rm.Y0 + PT * 0.5f;
		const float Y1 = Rm.Y1 >= HD - 1.f ? IY : Rm.Y1 - PT * 0.5f;
		Ctx.Inner = FBox2D(FVector2D(X0, Y0), FVector2D(X1, Y1));
		Ctx.Type = Rm.Type;
		Ctx.Floor = Rm.Floor;
		Ctx.Z = FloorZ(Rm.Floor);

		FLinearColor FloorColor = LightWood;
		switch (Rm.Type)
		{
		case ERoom::Kitchen: case ERoom::Bath: case ERoom::Laundry: FloorColor = Tile; break;
		case ERoom::Bedroom: FloorColor = Carpet; break;
		case ERoom::Kids: FloorColor = FLinearColor(0.45f, 0.55f, 0.7f); break;
		default: break;
		}
		const bool bStairRoom = Rm.Type == ERoom::Hall && Floors > 1;
		if (bStairRoom && Rm.Floor > 0)
		{
			// Leave the stair hole uncovered.
			BoxMinMax(FVector(X0, Y0, Ctx.Z), FVector(X1, SY0, Ctx.Z + 1.f), FloorColor, false, false);
			BoxMinMax(FVector(X0, SY1, Ctx.Z), FVector(X1, Y1, Ctx.Z + 1.f), FloorColor, false, false);
			BoxMinMax(bStairRight ? FVector(X0, SY0, Ctx.Z) : FVector(SX1, SY0, Ctx.Z), bStairRight ? FVector(SX0, SY1, Ctx.Z + 1.f) : FVector(X1, SY1, Ctx.Z + 1.f), FloorColor, false, false);
		}
		else
		{
			BoxMinMax(FVector(X0, Y0, Ctx.Z), FVector(X1, Y1, Ctx.Z + 1.f), FloorColor, false, false);
		}
		// Baseboard is implied by trim color on walls; add a ceiling lamp and a light.
		const FVector2D C2 = Ctx.Inner.GetCenter();
		const float CeilZ = FloorZ(Rm.Floor + 1) - SlabT - 1.f;
		if (!PropMesh(TEXT("CeilingLamp"), LampMesh, FVector(C2.X, C2.Y, CeilZ), FRotator::ZeroRotator, FVector(0.6f), false, false))
		{
			Cyl(FVector(C2.X, C2.Y, CeilZ - 6.f), 40.f, 6.f, FLinearColor(1.f, 0.95f, 0.8f), false, false);
		}
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
		Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(Root);
		Light->SetRelativeLocation(FVector(C2.X, C2.Y, CeilZ - 40.f));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(10.f);
		Light->SetAttenuationRadius(FMath::Max(Ctx.Inner.GetSize().X, Ctx.Inner.GetSize().Y) * 0.9f);
		Light->SetLightColor(FLinearColor(1.f, 0.85f, 0.65f));
		Light->SetCastShadows(false);
		Light->RegisterComponent();

		FurnishRoom(Ctx);
	}

	BuildRoof();
	for (int32 i = 0; i < WingSpans.Num(); ++i)
	{
		BuildWing(WingSpans[i].X, WingSpans[i].Y, i == 0 ? ERoom::Bedroom : ERoom::Office);
	}
	if (GarageSide != 0)
	{
		BuildGarage();
	}
	if (bPorch)
	{
		BuildPorch();
	}

	// Mailbox and house number post by the front walk.
	ActiveParent = nullptr;
}

void ASuburbHouse::BuildStairs(int32 Floor)
{
	const float IX = HW - T;
	const float X0 = bStairRight ? IX - StairW : -IX;
	const float X1 = bStairRight ? IX : -IX + StairW;
	const float Z0 = FloorZ(Floor);
	const int32 Steps = 15;
	const float Rise = FloorH / Steps;
	const float Run = 28.f;
	for (int32 i = 0; i < Steps; ++i)
	{
		const float Y = StairY0 + i * Run;
		BoxMinMax(FVector(X0, Y, Z0), FVector(X1, Y + Run, Z0 + (i + 1) * Rise), i % 2 ? Wood : Wood * 0.92f, true, false);
		BoxMinMax(FVector(X0, Y - 2.f, Z0 + (i + 1) * Rise - 3.f), FVector(X1, Y + Run, Z0 + (i + 1) * Rise + 0.5f), LightWood, false, false);
	}
	// Smooth invisible ramp along the nosings so the character walks up without snagging.
	const FVector Start(0.5f * (X0 + X1), StairY0 - Run, Z0);
	const FVector End(0.5f * (X0 + X1), StairY0 + (Steps - 1) * Run, Z0 + FloorH);
	const FVector Dir = (End - Start).GetSafeNormal();
	const FVector Up = FVector::CrossProduct(FVector::CrossProduct(Dir, FVector::UpVector), Dir).GetSafeNormal();
	const float Len = (End - Start).Size();
	UStaticMeshComponent* Ramp = AddPart(CubeMesh, (Start + End) * 0.5f - Up * 2.5f, FVector(Len, StairW, 5.f), Wood, Dir.Rotation(), true, false);
	Ramp->SetVisibility(false);
	Ramp->SetHiddenInGame(true);
	Ramp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Railing on the open side of the stairs and around the hole upstairs.
	const float RX = bStairRight ? X0 - 3.f : X1 + 3.f;
	for (int32 i = 0; i < Steps; i += 3)
	{
		const float Y = StairY0 + i * Run + Run * 0.5f;
		Box(FVector(RX, Y, Z0 + (i + 1) * Rise), FVector(5.f, 5.f, 90.f), White, false, false);
	}
	AddPart(CubeMesh, (Start + End) * 0.5f + FVector(RX - Start.X, 0.f, 0.f) + Up * 95.f, FVector(Len, 6.f, 6.f), DarkWood, Dir.Rotation(), false, false);

	const float ZU = FloorZ(Floor + 1);
	const float HoleY1 = StairY0 + StairRun - 28.f;
	BoxMinMax(FVector(RX - 4.f, StairY0, ZU), FVector(RX + 4.f, HoleY1, ZU + 95.f), Paint, true, true);
	BoxMinMax(FVector(X0, StairY0 - 8.f, ZU), FVector(X1, StairY0, ZU + 95.f), Paint, true, true);
	BoxMinMax(FVector(RX - 5.f, StairY0 - 9.f, ZU + 95.f), FVector(RX + 5.f, HoleY1, ZU + 100.f), DarkWood, false, false);
}

void ASuburbHouse::BuildRoof()
{
	const float Z = TopZ();
	const float Over = 45.f;
	const float RH = FMath::Clamp(FMath::Min(W, D) * 0.28f, 200.f, 320.f);
	// Fascia.
	BoxMinMax(FVector(-HW - Over, -HD - Over, Z - 25.f), FVector(HW + Over, HD + Over, Z), Trim, true, false);
	if (W >= D)
	{
		const float L = W + Over * 2.f;
		const float Half = HD + Over;
		Ramp(FVector(-L * 0.5f, 0.f, Z), FVector(L, Half, RH), Roof, 0.f, true);
		Ramp(FVector(L * 0.5f, 0.f, Z), FVector(L, Half, RH), Roof, 180.f, true);
		Box(FVector(0.f, 0.f, Z + RH - 8.f), FVector(L + 6.f, 24.f, 14.f), Roof * 0.7f, false, true);
	}
	else
	{
		const float L = D + Over * 2.f;
		const float Half = HW + Over;
		Ramp(FVector(0.f, -L * 0.5f, Z), FVector(L, Half, RH), Roof, 90.f, true);
		Ramp(FVector(0.f, L * 0.5f, Z), FVector(L, Half, RH), Roof, -90.f, true);
		Box(FVector(0.f, 0.f, Z + RH - 8.f), FVector(24.f, L + 6.f, 14.f), Roof * 0.7f, false, true);
	}
	if (bChimney)
	{
		const FVector CB(-HW * 0.55f, HD * 0.3f, Z - 10.f);
		Box(CB, FVector(70.f, 70.f, RH + 60.f), FLinearColor(0.5f, 0.22f, 0.15f), true, true);
		Box(CB + FVector(0, 0, RH + 60.f), FVector(84.f, 84.f, 10.f), Concrete, false, true);
	}
}

bool ASuburbHouse::InWing(float X, float Margin) const
{
	for (const FVector2D& Span : WingSpans)
	{
		if (X > Span.X - Margin && X < Span.Y + Margin)
		{
			return true;
		}
	}
	return false;
}

void ASuburbHouse::BuildWing(float X0, float X1, ERoom Type)
{
	const float WD = FMath::Clamp(D * 0.5f, 420.f, 520.f);
	const float Y0 = HD, Y1 = HD + WD;
	const float WW = X1 - X0;
	const float Top = FloorZ(1);
	const bool bLeft = X0 <= -HW + 1.f;

	BoxMinMax(FVector(X0, Y0 - T, 0.f), FVector(X1, Y1, FH), Concrete, true, false);

	FWall Back = { FVector2D(X0, Y1), FVector2D(1, 0), FVector2D(0, -1), WW, T, true, Siding, Paint };
	FWall LeftW = { FVector2D(X0, Y0), FVector2D(0, 1), FVector2D(1, 0), WD - T, T, true, Siding, Paint };
	FWall RightW = { FVector2D(X1, Y0), FVector2D(0, 1), FVector2D(-1, 0), WD - T, T, true, Siding, Paint };
	FWall& Outer = bLeft ? LeftW : RightW;
	FWall& Court = bLeft ? RightW : LeftW;

	auto Win = [&](const FWall& Wl, float A) -> FOpening
	{
		DoorSegs.Add({ 0, Wl.Origin + Wl.Dir * (A - 55.f), Wl.Origin + Wl.Dir * (A + 55.f), false });
		return { A - 55.f, A + 55.f, FH + 90.f, FH + 220.f, EOpen::Window };
	};
	BuildWall(Back, 0.f, Top, { Win(Back, WW * 0.5f) });
	BuildWall(Outer, 0.f, Top, { Win(Outer, Outer.Len * 0.5f) });
	// Courtyard side: a sliding patio door with a small deck.
	const float DA = Court.Len * 0.5f;
	DoorSegs.Add({ 0, Court.Origin + Court.Dir * (DA - 95.f), Court.Origin + Court.Dir * (DA + 95.f), true });
	BuildWall(Court, 0.f, Top, { { DA - 95.f, DA + 95.f, FH, FH + 215.f, EOpen::Sliding } });
	{
		const FVector P0 = WallPoint(Court, DA - 150.f, -170.f, 0.f);
		const FVector P1 = WallPoint(Court, DA + 150.f, 0.f, 18.f);
		BoxMinMax(P0.ComponentMin(P1), P0.ComponentMax(P1), LightWood, true, false);
	}
	Box(FVector(X0 + 5.f, Y1 - 5.f, 0.f), FVector(14.f, 14.f, Top), Trim, false, false);
	Box(FVector(X1 - 5.f, Y1 - 5.f, 0.f), FVector(14.f, 14.f, Top), Trim, false, false);

	// Ceiling and slab.
	BoxMinMax(FVector(X0, Y0, Top - SlabT), FVector(X1, Y1, Top), Concrete, true, false);
	BoxMinMax(FVector(X0 + T, Y0, Top - SlabT - 1.f), FVector(X1 - T, Y1 - T, Top - SlabT), White, false, false);

	// Gable roof with its ridge running back from the main roof.
	const float Over = 40.f;
	const float RH = FMath::Clamp(WW * 0.32f, 120.f, 170.f);
	float Ys = Y0;
	if (Floors == 1 && W >= D)
	{
		const float RHMain = FMath::Clamp(FMath::Min(W, D) * 0.28f, 200.f, 320.f);
		Ys = FMath::Max(0.f, (HD + 45.f) * (1.f - RH / RHMain) - 40.f); // starts inside the main roof
	}
	const float L = Y1 + Over - Ys;
	const float Half = WW * 0.5f + Over;
	const float CX = (X0 + X1) * 0.5f;
	BoxMinMax(FVector(X0 - Over, Y0, Top - 25.f), FVector(X1 + Over, Y1 + Over, Top), Trim, true, false);
	Ramp(FVector(CX, Ys, Top), FVector(L, Half, RH), Roof, 90.f, true);
	Ramp(FVector(CX, Ys + L, Top), FVector(L, Half, RH), Roof, -90.f, true);
	Box(FVector(CX, Ys + L * 0.5f, Top + RH - 8.f), FVector(24.f, L + 6.f, 14.f), Roof * 0.7f, false, true);

	// Room: floor, lamp, light, furniture.
	FRoomCtx Ctx;
	Ctx.Inner = FBox2D(FVector2D(X0 + T, Y0), FVector2D(X1 - T, Y1 - T));
	Ctx.Type = Type;
	Ctx.Floor = 0;
	Ctx.Z = FH;
	BoxMinMax(FVector(X0 + T, Y0 - T, FH), FVector(X1 - T, Y1 - T, FH + 1.f), Type == ERoom::Bedroom ? Carpet : LightWood, false, false);
	const FVector2D C2 = Ctx.Inner.GetCenter();
	const float CeilZ = Top - SlabT - 1.f;
	if (!PropMesh(TEXT("CeilingLamp"), LampMesh, FVector(C2.X, C2.Y, CeilZ), FRotator::ZeroRotator, FVector(0.6f), false, false))
	{
		Cyl(FVector(C2.X, C2.Y, CeilZ - 6.f), 40.f, 6.f, FLinearColor(1.f, 0.95f, 0.8f), false, false);
	}
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(FVector(C2.X, C2.Y, CeilZ - 40.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(10.f);
	Light->SetAttenuationRadius(FMath::Max(Ctx.Inner.GetSize().X, Ctx.Inner.GetSize().Y) * 0.9f);
	Light->SetLightColor(FLinearColor(1.f, 0.85f, 0.65f));
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	FurnishRoom(Ctx);
}

void ASuburbHouse::BuildGarage()
{
	const float GX0 = GarageSide > 0 ? HW : -HW - GarageW;
	const float GX1 = GarageSide > 0 ? HW + GarageW : -HW;
	const float GY0 = -HD;
	const float GY1 = -HD + GarageD;
	const float GH = 290.f;
	const float GF = 8.f;
	const FLinearColor GInner(0.7f, 0.7f, 0.68f);

	BoxMinMax(FVector(GX0, GY0, 0.f), FVector(GX1, GY1, GF), Concrete, true, false);

	FWall Front = { FVector2D(GX0, GY0), FVector2D(1, 0), FVector2D(0, 1), GarageW, T, true, Siding, GInner };
	FWall Back = { FVector2D(GX0, GY1), FVector2D(1, 0), FVector2D(0, -1), GarageW, T, true, Siding, GInner };
	const float OX = GarageSide > 0 ? GX1 : GX0;
	FWall Side = { FVector2D(OX, GY0 + T), FVector2D(0, 1), FVector2D(GarageSide > 0 ? -1.f : 1.f, 0), GarageD - 2.f * T, T, true, Siding, GInner };

	const float DoorW = 270.f;
	BuildWall(Front, 0.f, GH, { { GarageW * 0.5f - DoorW * 0.5f, GarageW * 0.5f + DoorW * 0.5f, GF, GF + 225.f, EOpen::GarageDoor } });
	const float BA = GarageSide > 0 ? GarageW * 0.7f : GarageW * 0.3f;
	BuildWall(Back, 0.f, GH, { { BA - 47.5f, BA + 47.5f, GF, GF + 212.f, EOpen::DoorCat } });
	BuildWall(Side, 0.f, GH, { { Side.Len * 0.5f - 55.f, Side.Len * 0.5f + 55.f, 120.f, 220.f, EOpen::Window } });
	{
		const FVector P0 = WallPoint(Back, BA - 70.f, -60.f, 0.f);
		const FVector P1 = WallPoint(Back, BA + 70.f, 0.f, 6.f);
		BoxMinMax(P0.ComponentMin(P1), P0.ComponentMax(P1), Concrete, true, false);
	}

	// Ceiling and flat roof.
	BoxMinMax(FVector(GX0, GY0, GH - 12.f), FVector(GX1, GY1, GH), GInner, true, false);
	BoxMinMax(FVector(GX0 - (GarageSide < 0 ? 35.f : 0.f), GY0 - 35.f, GH), FVector(GX1 + (GarageSide > 0 ? 35.f : 0.f), GY1 + 20.f, GH + 14.f), Roof, true, true);
	BoxMinMax(FVector(GX0 - (GarageSide < 0 ? 37.f : 0.f), GY0 - 37.f, GH - 10.f), FVector(GX1 + (GarageSide > 0 ? 37.f : 0.f), GY0 - 33.f, GH + 16.f), Trim, false, false);

	// Contents: a car, a workbench, shelves, bikes and boxes.
	const float CX = (GX0 + GX1) * 0.5f;
	{
		// The car is a prop spot like the furniture: with bPropsAsActors it becomes its own SuburbProp (Type Car) actor.
		const FVector CarPos(CX - GarageSide * 60.f, GY0 + 300.f, GF);
		FHousePropSpot& Spot = PropSpots.AddDefaulted_GetRef();
		Spot.Name = TEXT("Car");
		Spot.ActorClass = ASuburbProp::StaticClass();
		Spot.Relative = FTransform(FRotator(0.f, 90.f, 0.f), CarPos);
		if (!bPropsAsActors)
		{
			Car(CarPos, 90.f, Preset % 2 ? FLinearColor(0.6f, 0.05f, 0.05f) : FLinearColor(0.1f, 0.18f, 0.4f));
		}
	}
	const float WallX = GarageSide > 0 ? GX1 - T : GX0 + T;
	const float Sgn = GarageSide > 0 ? -1.f : 1.f;
	Box(FVector(WallX + Sgn * 35.f, GY1 - 200.f, GF), FVector(70.f, 180.f, 90.f), Wood, true, false);
	Box(FVector(WallX + Sgn * 35.f, GY1 - 200.f, GF + 90.f), FVector(74.f, 184.f, 5.f), DarkWood, true, false);
	Box(FVector(WallX + Sgn * 5.f, GY1 - 200.f, GF + 120.f), FVector(4.f, 160.f, 90.f), FLinearColor(0.5f, 0.45f, 0.35f), false, false);
	Box(FVector(WallX + Sgn * 30.f, GY1 - 420.f, GF), FVector(55.f, 160.f, 190.f), Steel, true, false);
	for (int32 k = 0; k < 4; ++k)
	{
		Box(FVector(WallX + Sgn * 30.f, GY1 - 420.f + Rng.FRandRange(-40.f, 40.f), GF + 10.f + k * 46.f), FVector(45.f, 55.f, 30.f), FLinearColor(0.6f, 0.45f, 0.25f), false, false);
	}
	Box(FVector(CX + GarageSide * 150.f, GY1 - 70.f, GF), FVector(60.f, 60.f, 50.f), FLinearColor(0.6f, 0.45f, 0.25f), true, false);
	Box(FVector(CX + GarageSide * 150.f, GY1 - 70.f, GF + 50.f), FVector(50.f, 50.f, 40.f), FLinearColor(0.55f, 0.4f, 0.22f), true, false);
	TrashCan(FVector(CX - GarageSide * 120.f, GY1 - 60.f, GF));

	// Light.
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(FVector(CX, (GY0 + GY1) * 0.5f, GH - 40.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(12.f);
	Light->SetAttenuationRadius(800.f);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	Box(FVector(CX, (GY0 + GY1) * 0.5f, GH - 18.f), FVector(120.f, 12.f, 6.f), FLinearColor(1.f, 1.f, 0.95f), false, false);
}

void ASuburbHouse::BuildPorch()
{
	float DoorX = 0.f;
	for (const FOpenSpec& S : Opens)
	{
		if (S.Side == ESide::Front && (S.Kind == EOpen::Door || S.Kind == EOpen::DoorCat))
		{
			DoorX = S.Pos;
		}
	}
	const float PX0 = FMath::Max(-HW, DoorX - 260.f);
	const float PX1 = FMath::Min(HW, DoorX + 260.f);
	const float PY0 = -HD - 230.f;
	BoxMinMax(FVector(PX0, PY0, 0.f), FVector(PX1, -HD, 20.f), LightWood, true, false);
	BoxMinMax(FVector(DoorX - 80.f, PY0 - 40.f, 0.f), FVector(DoorX + 80.f, PY0, 10.f), Concrete, true, false);
	const float PH = 265.f;
	for (const float X : { PX0 + 12.f, PX1 - 12.f })
	{
		Box(FVector(X, PY0 + 12.f, 20.f), FVector(16.f, 16.f, PH - 20.f), Trim, true, true);
		Box(FVector(X, PY0 + 12.f, 20.f), FVector(22.f, 22.f, 25.f), Trim, false, false);
	}
	BoxMinMax(FVector(PX0 - 20.f, PY0 - 20.f, PH), FVector(PX1 + 20.f, -HD, PH + 14.f), Roof, true, true);
	BoxMinMax(FVector(PX0 - 22.f, PY0 - 22.f, PH - 18.f), FVector(PX1 + 22.f, PY0 - 16.f, PH + 16.f), Trim, false, false);
	// Porch swing bench.
	Box(FVector(PX0 + 90.f, -HD - 60.f, 20.f), FVector(120.f, 50.f, 45.f), White, true, false);
	Box(FVector(PX0 + 90.f, -HD - 38.f, 65.f), FVector(120.f, 6.f, 45.f), White, false, false);
}

// ---------------------------------------------------------------------------
// Furniture placement

bool ASuburbHouse::FindSpot(FRoomCtx& Ctx, float Len, float Depth, bool bTall, bool bCenterFirst, FVector& OutPos, float& OutYaw, int32 OnlyEdge)
{
	const FBox2D& In = Ctx.Inner;
	TArray<FBox2D> Obstacles;
	for (const FDoorSeg& S : DoorSegs)
	{
		if (S.Floor != Ctx.Floor || (!S.bDoor && !bTall))
		{
			continue;
		}
		const FVector2D Mn = S.P0.ComponentMin(S.P1);
		const FVector2D Mx = S.P0.ComponentMax(S.P1);
		const bool bAlongX = Mx.X - Mn.X > Mx.Y - Mn.Y;
		const float Perp = S.bDoor ? 115.f : 40.f;
		const FVector2D Ex = bAlongX ? FVector2D(15.f, Perp) : FVector2D(Perp, 15.f);
		Obstacles.Add(FBox2D(Mn - Ex, Mx + Ex));
	}
	if (Floors > 1)
	{
		const float IX = HW - T;
		const float X0 = bStairRight ? IX - StairW : -IX;
		const float X1 = bStairRight ? IX : -IX + StairW;
		Obstacles.Add(FBox2D(FVector2D(X0 - 70.f, StairY0 - 110.f), FVector2D(X1 + 70.f, StairY0 + StairRun + 90.f)));
	}

	const int32 Start = Rng.RandRange(0, 3);
	for (int32 k = 0; k < 4; ++k)
	{
		const int32 E = OnlyEdge >= 0 ? OnlyEdge : (Start + k) % 4;
		if (OnlyEdge >= 0 && k > 0)
		{
			break;
		}
		const bool bX = E < 2;
		const float Min = bX ? In.Min.X : In.Min.Y;
		const float Max = bX ? In.Max.X : In.Max.Y;
		const float Lo = Min + Len * 0.5f + 2.f;
		const float Hi = Max - Len * 0.5f - 2.f;
		if (Lo > Hi)
		{
			continue;
		}
		TArray<float> Cands;
		for (float C = Lo; C <= Hi + 0.1f; C += 20.f)
		{
			Cands.Add(C);
		}
		Cands.Add(Hi);
		const float Mid = (Lo + Hi) * 0.5f;
		if (bCenterFirst)
		{
			Cands.Sort([Mid](float A, float B) { return FMath::Abs(A - Mid) < FMath::Abs(B - Mid); });
		}
		else
		{
			Cands.Sort([Lo, Hi](float A, float B) { return FMath::Min(A - Lo, Hi - A) < FMath::Min(B - Lo, Hi - B); });
		}
		for (const float C : Cands)
		{
			FBox2D R;
			FVector2D P;
			float Yaw = 0.f;
			switch (E)
			{
			case 0: R = FBox2D(FVector2D(C - Len * 0.5f, In.Min.Y), FVector2D(C + Len * 0.5f, In.Min.Y + Depth)); P = FVector2D(C, In.Min.Y + Depth * 0.5f); Yaw = 180.f; break;
			case 1: R = FBox2D(FVector2D(C - Len * 0.5f, In.Max.Y - Depth), FVector2D(C + Len * 0.5f, In.Max.Y)); P = FVector2D(C, In.Max.Y - Depth * 0.5f); Yaw = 0.f; break;
			case 2: R = FBox2D(FVector2D(In.Min.X, C - Len * 0.5f), FVector2D(In.Min.X + Depth, C + Len * 0.5f)); P = FVector2D(In.Min.X + Depth * 0.5f, C); Yaw = 90.f; break;
			default: R = FBox2D(FVector2D(In.Max.X - Depth, C - Len * 0.5f), FVector2D(In.Max.X, C + Len * 0.5f)); P = FVector2D(In.Max.X - Depth * 0.5f, C); Yaw = -90.f; break;
			}
			const FBox2D Test(R.Min + FVector2D(1.f), R.Max - FVector2D(1.f));
			bool bOk = true;
			for (const FBox2D& Ob : Obstacles)
			{
				if (Test.Intersect(Ob)) { bOk = false; break; }
			}
			if (bOk)
			{
				for (const FBox2D& Ob : Ctx.Placed)
				{
					if (Test.Intersect(Ob)) { bOk = false; break; }
				}
			}
			if (bOk)
			{
				Ctx.Placed.Add(R);
				OutPos = FVector(P.X, P.Y, Ctx.Z);
				OutYaw = Yaw;
				return true;
			}
		}
	}
	return false;
}

void ASuburbHouse::FurnishRoom(FRoomCtx& Ctx)
{
	const FVector2D C2 = Ctx.Inner.GetCenter();
	const FVector Center(C2.X, C2.Y, Ctx.Z);
	const FVector2D Size = Ctx.Inner.GetSize();
	FVector P;
	float Y;
	auto Fwd = [](float Yaw) { return FRotator(0.f, Yaw, 0.f).RotateVector(FVector(0.f, -1.f, 0.f)); };
	static const FLinearColor Fabrics[] = {
		FLinearColor(0.25f, 0.35f, 0.55f), FLinearColor(0.55f, 0.25f, 0.2f), FLinearColor(0.35f, 0.45f, 0.3f),
		FLinearColor(0.6f, 0.55f, 0.45f), FLinearColor(0.4f, 0.3f, 0.45f), FLinearColor(0.7f, 0.5f, 0.2f) };
	auto Fabric = [&]() { return Fabrics[Rng.RandRange(0, 5)]; };

	auto AddCenter = [&](float SX, float SY) -> bool
	{
		const FBox2D R(C2 - FVector2D(SX, SY) * 0.5f, C2 + FVector2D(SX, SY) * 0.5f);
		for (const FBox2D& Ob : Ctx.Placed)
		{
			if (R.Intersect(Ob)) return false;
		}
		for (const FDoorSeg& S : DoorSegs)
		{
			if (S.Floor != Ctx.Floor || !S.bDoor) continue;
			const FBox2D DB(S.P0.ComponentMin(S.P1) - FVector2D(100.f), S.P0.ComponentMax(S.P1) + FVector2D(100.f));
			if (R.Intersect(DB)) return false;
		}
		Ctx.Placed.Add(R);
		return true;
	};

	switch (Ctx.Type)
	{
	case ERoom::Living:
	{
		const FLinearColor SofaColor = Fabric();
		if (FindSpot(Ctx, 230.f, 95.f, false, true, P, Y))
		{
			// Starter Content couch if present (its length runs along mesh Y, seat facing mesh +X).
			if (!PropMesh(TEXT("Sofa"), CouchMesh, P + FVector(0, 0, 0), FRotator(0.f, Y - 90.f, 0.f), FVector(0.85f), true, true))
			{
				Sofa(P, Y, 220.f, SofaColor);
			}
			const FVector T2 = P + Fwd(Y) * 120.f;
			Box(T2, FVector(110.f, 60.f, 40.f), DarkWood, true, false, Y);
			Box(T2 + FVector(0, 0, 40.f), FVector(30.f, 20.f, 4.f), FLinearColor(0.7f, 0.2f, 0.15f), false, false, Y);
			Rug(T2, Y == 0.f || Y == 180.f ? 300.f : 220.f, Y == 0.f || Y == 180.f ? 220.f : 300.f, Fabric());
		}
		if (FindSpot(Ctx, 160.f, 50.f, false, true, P, Y)) TVStand(P, Y);
		if (FindSpot(Ctx, 95.f, 90.f, false, false, P, Y)) Sofa(P, Y, 95.f, SofaColor * 0.8f);
		if (FindSpot(Ctx, 110.f, 34.f, true, false, P, Y)) Bookshelf(P, Y, 110.f, 190.f);
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) Plant(P);
		break;
	}
	case ERoom::Kitchen:
	{
		for (const float L : { 320.f, 260.f, 200.f, 150.f })
		{
			if (FindSpot(Ctx, L, 64.f, true, false, P, Y)) { KitchenRun(P, Y, L); break; }
		}
		if (FindSpot(Ctx, 80.f, 72.f, true, false, P, Y)) Fridge(P, Y);
		if (Size.X > 330.f && Size.Y > 330.f && AddCenter(200.f, 170.f))
		{
			TableWithChairs(Center, 120.f, 80.f, 4, LightWood);
			// Leftover pizza.
			Box(Center + FVector(10.f, 0, 77.f), FVector(40.f, 40.f, 4.f), FLinearColor(0.75f, 0.6f, 0.4f), false, false, 15.f);
		}
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) TrashCan(P, FLinearColor(0.6f, 0.6f, 0.62f));
		break;
	}
	case ERoom::Dining:
	{
		if (AddCenter(FMath::Min(320.f, Size.X - 80.f), FMath::Min(240.f, Size.Y - 80.f)))
		{
			const bool bLongX = Size.X >= Size.Y;
			TableWithChairs(Center, bLongX ? 190.f : 100.f, bLongX ? 100.f : 190.f, 6, DarkWood);
		}
		if (FindSpot(Ctx, 170.f, 48.f, false, true, P, Y))
		{
			YawBox(P, Y, FVector::ZeroVector, FVector(170.f, 48.f, 85.f), Wood, true, false);
			Cyl(P + FVector(0, 0, 85.f), 25.f, 30.f, FLinearColor(0.8f, 0.8f, 0.75f), false, false);
		}
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) Plant(P);
		break;
	}
	case ERoom::Bedroom:
	case ERoom::Kids:
	{
		const bool bKids = Ctx.Type == ERoom::Kids;
		const float BW = bKids ? 100.f : 160.f;
		if (FindSpot(Ctx, BW + 110.f, 210.f, false, true, P, Y))
		{
			Bed(P, Y, BW, bKids ? FLinearColor(0.85f, 0.4f, 0.1f) : Fabric());
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				Nightstand(P + FRotator(0, Y, 0).RotateVector(FVector(Side * (BW * 0.5f + 30.f), 82.f, 0.f)), Y);
			}
		}
		if (FindSpot(Ctx, 155.f, 66.f, true, false, P, Y)) Wardrobe(P, Y, 150.f);
		if (bKids)
		{
			if (FindSpot(Ctx, 130.f, 70.f, false, false, P, Y)) Desk(P, Y);
			if (FindSpot(Ctx, 80.f, 50.f, false, false, P, Y))
			{
				YawBox(P, Y, FVector::ZeroVector, FVector(80.f, 50.f, 45.f), FLinearColor(0.2f, 0.5f, 0.8f), true, false);
				Ball(P + FVector(0, 0, 60.f), FVector(30.f), FLinearColor(0.9f, 0.2f, 0.2f), true, false);
			}
			Rug(Center, 180.f, 140.f, FLinearColor(0.3f, 0.7f, 0.4f));
		}
		else
		{
			if (FindSpot(Ctx, 110.f, 50.f, false, false, P, Y))
			{
				YawBox(P, Y, FVector::ZeroVector, FVector(110.f, 50.f, 85.f), LightWood, true, false);
				YawBox(P, Y, FVector(0, 22.f, 100.f), FVector(70.f, 3.f, 70.f), FLinearColor(0.7f, 0.75f, 0.8f), false, false);
			}
		}
		if (FindSpot(Ctx, 45.f, 45.f, false, false, P, Y)) Plant(P);
		break;
	}
	case ERoom::Bath:
	{
		if (FindSpot(Ctx, 172.f, 78.f, false, false, P, Y)) Bathtub(P, Y);
		if (FindSpot(Ctx, 50.f, 65.f, false, false, P, Y)) Toilet(P, Y);
		if (FindSpot(Ctx, 90.f, 55.f, false, true, P, Y)) Vanity(P, Y);
		Rug(Center, 90.f, 60.f, FLinearColor(0.3f, 0.5f, 0.6f));
		break;
	}
	case ERoom::Office:
	{
		if (FindSpot(Ctx, 140.f, 70.f, false, true, P, Y)) Desk(P, Y);
		if (FindSpot(Ctx, 120.f, 34.f, true, false, P, Y)) Bookshelf(P, Y, 120.f, 200.f);
		if (FindSpot(Ctx, 120.f, 34.f, true, false, P, Y)) Bookshelf(P, Y, 120.f, 200.f);
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) Plant(P);
		break;
	}
	case ERoom::Laundry:
	{
		if (FindSpot(Ctx, 140.f, 68.f, false, false, P, Y))
		{
			const FVector R = FRotator(0, Y, 0).RotateVector(FVector(35.f, 0, 0));
			Washer(P - R, Y, Porcelain);
			Washer(P + R, Y, FLinearColor(0.85f, 0.86f, 0.88f));
		}
		if (FindSpot(Ctx, 100.f, 34.f, true, false, P, Y)) Bookshelf(P, Y, 100.f, 180.f);
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) Cyl(P, 45.f, 40.f, FLinearColor(0.7f, 0.6f, 0.4f), true, false);
		break;
	}
	case ERoom::Hall:
	default:
	{
		if (FindSpot(Ctx, 100.f, 38.f, false, false, P, Y))
		{
			YawBox(P, Y, FVector::ZeroVector, FVector(100.f, 38.f, 80.f), DarkWood, true, false);
			YawBox(P, Y, FVector(0, 17.f, 110.f), FVector(60.f, 3.f, 80.f), FLinearColor(0.7f, 0.75f, 0.8f), false, false);
		}
		if (FindSpot(Ctx, 50.f, 50.f, false, false, P, Y)) Plant(P);
		break;
	}
	}
}

// ---------------------------------------------------------------------------
// Furniture pieces

void ASuburbHouse::Sofa(const FVector& O, float Yaw, float Len, const FLinearColor& C)
{
	YawBox(O, Yaw, FVector(0, 0, 0), FVector(Len, 90.f, 42.f), C * 0.85f, true, false);
	YawBox(O, Yaw, FVector(0, -6.f, 42.f), FVector(Len - 36.f, 72.f, 12.f), C, false, false);
	YawBox(O, Yaw, FVector(0, 35.f, 0), FVector(Len, 20.f, 85.f), C * 0.8f, true, false);
	YawBox(O, Yaw, FVector(-Len * 0.5f + 9.f, 0, 0), FVector(18.f, 90.f, 62.f), C * 0.75f, true, false);
	YawBox(O, Yaw, FVector(Len * 0.5f - 9.f, 0, 0), FVector(18.f, 90.f, 62.f), C * 0.75f, true, false);
}

void ASuburbHouse::Bed(const FVector& O, float Yaw, float Wid, const FLinearColor& Blanket)
{
	YawBox(O, Yaw, FVector(0, 0, 0), FVector(Wid, 205.f, 32.f), Wood, true, false);
	YawBox(O, Yaw, FVector(0, 0, 32.f), FVector(Wid - 6.f, 198.f, 22.f), Porcelain, true, false);
	YawBox(O, Yaw, FVector(0, -35.f, 54.f), FVector(Wid - 2.f, 130.f, 5.f), Blanket, false, false);
	YawBox(O, Yaw, FVector(0, 101.f, 0), FVector(Wid + 10.f, 8.f, 110.f), DarkWood, true, false);
	const int32 Pillows = Wid > 120.f ? 2 : 1;
	for (int32 i = 0; i < Pillows; ++i)
	{
		const float X = Pillows == 1 ? 0.f : (i == 0 ? -Wid * 0.25f : Wid * 0.25f);
		YawBox(O, Yaw, FVector(X, 75.f, 54.f), FVector(Wid / Pillows - 16.f, 38.f, 13.f), FLinearColor::White, false, false);
	}
}

void ASuburbHouse::Nightstand(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(45.f, 40.f, 55.f), LightWood, true, false);
	Cyl(O + FVector(0, 0, 55.f), 14.f, 28.f, FLinearColor(0.85f, 0.8f, 0.6f), false, false);
	Cone(O + FVector(0, 0, 75.f), 30.f, 22.f, FLinearColor(0.95f, 0.9f, 0.75f), false, false);
}

void ASuburbHouse::Wardrobe(const FVector& O, float Yaw, float Len)
{
	// A separate multi-part actor (BP_SlidingWardrobe if it exists, else the C++ class) as a child actor.
	static const TCHAR* WardrobeBP = TEXT("/Game/Suburb/Blueprints/BP_SlidingWardrobe.BP_SlidingWardrobe_C");
	// FindObject first: a load that failed before the Blueprint existed is remembered as missing.
	UClass* Cls = FindObject<UClass>(nullptr, WardrobeBP);
	if (!Cls) Cls = LoadClass<AActor>(nullptr, WardrobeBP, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Cls)
	{
		Cls = ASlidingWardrobe::StaticClass();
	}
	FHousePropSpot& Spot = PropSpots.AddDefaulted_GetRef();
	Spot.Name = TEXT("Wardrobe");
	Spot.ActorClass = Cls;
	Spot.Relative = FTransform(FRotator(0.f, Yaw, 0.f), O);
	if (bPropsAsActors)
	{
		return;
	}
	UChildActorComponent* Child = NewObject<UChildActorComponent>(this, NAME_None, RF_Transactional);
	Child->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Child->SetMobility(EComponentMobility::Movable);
	Child->SetupAttachment(Root);
	Child->SetRelativeLocationAndRotation(O, FRotator(0.f, Yaw, 0.f));
	Child->SetChildActorClass(Cls);
	Child->RegisterComponent();
}

bool ASuburbHouse::PropMesh(const TCHAR* Name, UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale, bool bCollide, bool bShadow)
{
	if (!Mesh)
	{
		return false;
	}
	FHousePropSpot& Spot = PropSpots.AddDefaulted_GetRef();
	Spot.Name = Name;
	Spot.Mesh = Mesh;
	Spot.Relative = FTransform(Rotation, Location, Scale);
	Spot.bCollide = bCollide;
	Spot.bShadow = bShadow;
	return bPropsAsActors || MeshPart(Mesh, Location, Rotation, Scale, bCollide, bShadow) != nullptr;
}

void ASuburbHouse::Bookshelf(const FVector& O, float Yaw, float Len, float H)
{
	YawBox(O, Yaw, FVector(0, 14.f, 0), FVector(Len, 4.f, H), DarkWood, true, false);
	YawBox(O, Yaw, FVector(-Len * 0.5f + 3.f, 0, 0), FVector(6.f, 32.f, H), DarkWood, true, false);
	YawBox(O, Yaw, FVector(Len * 0.5f - 3.f, 0, 0), FVector(6.f, 32.f, H), DarkWood, true, false);
	const int32 Boards = FMath::Max(2, FMath::RoundToInt(H / 45.f));
	const float Step = (H - 4.f) / Boards;
	for (int32 b = 0; b <= Boards; ++b)
	{
		const float Z = b * Step;
		YawBox(O, Yaw, FVector(0, 0, Z), FVector(Len - 6.f, 32.f, 4.f), DarkWood, b == 0 || b == Boards, false);
		if (b == Boards) break;
		float X = -Len * 0.5f + 8.f;
		while (X < Len * 0.5f - 22.f)
		{
			const float BW = Rng.FRandRange(10.f, 26.f);
			if (X + BW > Len * 0.5f - 7.f) break;
			YawBox(O, Yaw, FVector(X + BW * 0.5f, 2.f, Z + 4.f), FVector(BW - 1.f, 22.f, FMath::Min(Rng.FRandRange(22.f, 32.f), Step - 8.f)),
				FLinearColor::MakeFromHSV8(static_cast<uint8>(Rng.RandRange(0, 255)), 150, 170), false, false);
			X += BW + Rng.FRandRange(0.f, 10.f);
		}
	}
}

void ASuburbHouse::KitchenRun(const FVector& O, float Yaw, float Len)
{
	const FLinearColor Cab = Accent * 0.35f + FLinearColor(0.55f, 0.55f, 0.52f);
	YawBox(O, Yaw, FVector(0, 2.f, 0), FVector(Len, 60.f, 88.f), Cab, true, false);
	YawBox(O, Yaw, FVector(0, 0, 88.f), FVector(Len + 2.f, 64.f, 4.f), FLinearColor(0.15f, 0.15f, 0.16f), true, false);
	YawBox(O, Yaw, FVector(0, 31.f, 92.f), FVector(Len, 2.f, 55.f), Tile, false, false);
	YawBox(O, Yaw, FVector(0, 15.f, 150.f), FVector(Len, 34.f, 70.f), Cab, true, true);
	// Doors lines.
	const int32 N = FMath::Max(2, FMath::RoundToInt(Len / 60.f));
	for (int32 i = 1; i < N; ++i)
	{
		YawBox(O, Yaw, FVector(-Len * 0.5f + Len * i / N, -28.5f, 4.f), FVector(1.5f, 1.f, 80.f), Cab * 0.7f, false, false);
	}
	// Sink and stove.
	YawBox(O, Yaw, FVector(-Len * 0.25f, 0, 91.f), FVector(55.f, 40.f, 2.f), Steel, false, false);
	YawBox(O, Yaw, FVector(-Len * 0.25f, 24.f, 92.f), FVector(4.f, 4.f, 30.f), Steel, false, false);
	YawBox(O, Yaw, FVector(Len * 0.25f, 0, 91.f), FVector(60.f, 56.f, 2.f), Black, false, false);
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector L((i % 2 ? 14.f : -14.f) + Len * 0.25f, i < 2 ? -13.f : 13.f, 93.f);
		Cyl(O + FRotator(0, Yaw, 0).RotateVector(L), 18.f, 1.f, FLinearColor(0.25f, 0.25f, 0.25f), false, false);
	}
	// A pot and a fruit bowl.
	Cyl(O + FRotator(0, Yaw, 0).RotateVector(FVector(Len * 0.25f - 14.f, -13.f, 94.f)), 22.f, 16.f, Steel, false, false);
	Cyl(O + FRotator(0, Yaw, 0).RotateVector(FVector(0.f, -5.f, 92.f)), 30.f, 8.f, White, false, false);
	for (int32 i = 0; i < 3; ++i)
	{
		Ball(O + FRotator(0, Yaw, 0).RotateVector(FVector(-6.f + i * 6.f, -5.f + (i == 1 ? 6.f : 0.f), 104.f)), FVector(9.f), i == 1 ? FLinearColor(0.9f, 0.75f, 0.1f) : FLinearColor(0.7f, 0.1f, 0.05f), false, false);
	}
}

void ASuburbHouse::Fridge(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(76.f, 70.f, 185.f), Steel, true, true);
	YawBox(O, Yaw, FVector(0, -35.5f, 120.f), FVector(74.f, 1.f, 1.5f), Black, false, false);
	YawBox(O, Yaw, FVector(28.f, -37.f, 70.f), FVector(3.f, 3.f, 40.f), Black, false, false);
	YawBox(O, Yaw, FVector(28.f, -37.f, 135.f), FVector(3.f, 3.f, 30.f), Black, false, false);
}

void ASuburbHouse::TableWithChairs(const FVector& Center, float TW, float TD, int32 Chairs, const FLinearColor& C)
{
	Box(Center + FVector(0, 0, 72.f), FVector(TW, TD, 5.f), C, true, false);
	for (int32 SX = -1; SX <= 1; SX += 2)
	{
		for (int32 SY = -1; SY <= 1; SY += 2)
		{
			Box(Center + FVector(SX * (TW * 0.5f - 6.f), SY * (TD * 0.5f - 6.f), 0.f), FVector(6.f, 6.f, 72.f), C * 0.7f, true, false);
		}
	}
	const bool bLongX = TW >= TD;
	auto Chair = [&](const FVector& P, float Yaw)
	{
		if (PropMesh(TEXT("Chair"), ChairMesh, P, FRotator(0.f, Yaw - 90.f, 0.f), FVector(0.6f), true, false))
		{
			return;
		}
		YawBox(P, Yaw, FVector::ZeroVector, FVector(42.f, 42.f, 45.f), C * 0.8f, true, false);
		YawBox(P, Yaw, FVector(0, 19.f, 45.f), FVector(42.f, 5.f, 45.f), C * 0.8f, true, false);
	};
	const int32 PerSide = FMath::Max(1, Chairs / 2);
	for (int32 i = 0; i < PerSide; ++i)
	{
		const float T2 = PerSide == 1 ? 0.f : -0.5f + float(i) / (PerSide - 1);
		if (bLongX)
		{
			Chair(Center + FVector(T2 * (TW - 70.f), -TD * 0.5f - 25.f, 0.f), 180.f);
			Chair(Center + FVector(T2 * (TW - 70.f), TD * 0.5f + 25.f, 0.f), 0.f);
		}
		else
		{
			Chair(Center + FVector(-TW * 0.5f - 25.f, T2 * (TD - 70.f), 0.f), 90.f);
			Chair(Center + FVector(TW * 0.5f + 25.f, T2 * (TD - 70.f), 0.f), -90.f);
		}
	}
}

void ASuburbHouse::Rug(const FVector& Center, float SX, float SY, const FLinearColor& C)
{
	Box(Center + FVector(0, 0, 1.f), FVector(SX, SY, 1.f), C, false, false);
	Box(Center + FVector(0, 0, 1.f), FVector(SX - 24.f, SY - 24.f, 1.3f), C * 0.7f + FLinearColor(0.2f, 0.2f, 0.2f) * 0.3f, false, false);
}

void ASuburbHouse::Bathtub(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(170.f, 76.f, 56.f), Porcelain, true, false);
	YawBox(O, Yaw, FVector(0, 0, 50.f), FVector(150.f, 56.f, 7.f), FLinearColor(0.45f, 0.65f, 0.8f), false, false);
	YawBox(O, Yaw, FVector(-75.f, 30.f, 56.f), FVector(5.f, 5.f, 25.f), Steel, false, false);
}

void ASuburbHouse::Toilet(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector(0, -5.f, 0), FVector(38.f, 50.f, 40.f), Porcelain, true, false);
	YawBox(O, Yaw, FVector(0, 22.f, 0), FVector(42.f, 18.f, 78.f), Porcelain, true, false);
	YawBox(O, Yaw, FVector(0, -6.f, 40.f), FVector(40.f, 50.f, 3.f), FLinearColor(0.85f, 0.85f, 0.88f), false, false);
}

void ASuburbHouse::Vanity(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(88.f, 52.f, 82.f), FLinearColor(0.35f, 0.4f, 0.45f), true, false);
	YawBox(O, Yaw, FVector(0, 0, 82.f), FVector(90.f, 54.f, 4.f), Porcelain, true, false);
	YawBox(O, Yaw, FVector(0, -4.f, 85.f), FVector(44.f, 32.f, 2.f), FLinearColor(0.8f, 0.82f, 0.85f), false, false);
	YawBox(O, Yaw, FVector(0, 25.f, 115.f), FVector(70.f, 2.f, 80.f), FLinearColor(0.7f, 0.78f, 0.85f), false, false);
}

void ASuburbHouse::Desk(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector(0, 0, 72.f), FVector(135.f, 66.f, 4.f), LightWood, true, false);
	YawBox(O, Yaw, FVector(-60.f, 0, 0), FVector(6.f, 60.f, 72.f), DarkWood, true, false);
	YawBox(O, Yaw, FVector(60.f, 0, 0), FVector(6.f, 60.f, 72.f), DarkWood, true, false);
	YawBox(O, Yaw, FVector(0, 15.f, 76.f), FVector(60.f, 4.f, 36.f), Black, false, false);
	YawBox(O, Yaw, FVector(0, -12.f, 76.f), FVector(45.f, 15.f, 2.f), FLinearColor(0.2f, 0.2f, 0.22f), false, false);
	YawBox(O, Yaw, FVector(0, -60.f, 0), FVector(48.f, 48.f, 48.f), FLinearColor(0.15f, 0.15f, 0.18f), true, false);
	YawBox(O, Yaw, FVector(0, -82.f, 48.f), FVector(46.f, 6.f, 50.f), FLinearColor(0.15f, 0.15f, 0.18f), true, false);
}

void ASuburbHouse::TVStand(const FVector& O, float Yaw)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(155.f, 45.f, 50.f), DarkWood, true, false);
	YawBox(O, Yaw, FVector(0, 5.f, 52.f), FVector(130.f, 5.f, 76.f), Black, true, false);
	YawBox(O, Yaw, FVector(0, 5.f, 50.f), FVector(30.f, 20.f, 3.f), Black, false, false);
}

void ASuburbHouse::Washer(const FVector& O, float Yaw, const FLinearColor& C)
{
	YawBox(O, Yaw, FVector::ZeroVector, FVector(66.f, 66.f, 88.f), C, true, false);
	const FVector Door = O + FRotator(0, Yaw, 0).RotateVector(FVector(0, -33.f, 45.f));
	AddPart(CylinderMesh, Door, FVector(40.f, 40.f, 2.f), FLinearColor(0.2f, 0.25f, 0.3f), FRotator(90.f, Yaw + 90.f, 0.f), false, false);
}

void ASuburbHouse::Plant(const FVector& O)
{
	Cyl(O, 36.f, 38.f, FLinearColor(0.6f, 0.3f, 0.18f), true, false);
	Ball(O + FVector(0, 0, 70.f), FVector(55.f, 55.f, 70.f), Leaf, false, false);
}

// ---------------------------------------------------------------------------
// Runtime

void ASuburbHouse::BeginPlay()
{
	Super::BeginPlay();
	for (FHouseDoor& Door : Doors)
	{
		Door.Alpha = 0.f;
		Door.Target = 0.f;
	}
}

int32 ASuburbHouse::FindInteraction(const UPrimitiveComponent* Trigger) const
{
	for (int32 i = 0; i < Doors.Num(); ++i)
	{
		if (Doors[i].Trigger == Trigger)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool ASuburbHouse::IsInteractive(int32 Index) const
{
	return Doors.IsValidIndex(Index) && (Doors[Index].Kind == EHouseDoorKind::Hinged || Doors[Index].Kind == EHouseDoorKind::Sliding || Doors[Index].Kind == EHouseDoorKind::Garage);
}

FString ASuburbHouse::GetPrompt(int32 Index) const
{
	if (!Doors.IsValidIndex(Index))
	{
		return FString();
	}
	const FHouseDoor& Door = Doors[Index];
	if (!IsInteractive(Index))
	{
		return Door.Label;
	}
	return FString::Printf(TEXT("[E]  %s %s"), Door.Target > 0.5f ? TEXT("Close") : TEXT("Open"), *Door.Label);
}

FVector ASuburbHouse::GetPromptLocation(int32 Index) const
{
	return Doors.IsValidIndex(Index) ? GetActorTransform().TransformPosition(Doors[Index].PromptLocal) : GetActorLocation();
}

static FTransform ClosedWorld(const FHouseDoor& Door)
{
	const USceneComponent* Parent = Door.Pivot ? Door.Pivot->GetAttachParent() : nullptr;
	const FTransform ParentT = Parent ? Parent->GetComponentTransform() : FTransform::Identity;
	return FTransform(Door.ClosedRotation, Door.ClosedLocation) * ParentT;
}

void ASuburbHouse::Interact(int32 Index, const AActor* By)
{
	if (!IsInteractive(Index))
	{
		return;
	}
	FHouseDoor& Door = Doors[Index];
	if (Door.Target > 0.5f)
	{
		Door.Target = 0.f;
		return;
	}
	if (Door.Kind == EHouseDoorKind::Hinged && By)
	{
		const FTransform Ref = ClosedWorld(Door);
		const FVector InW = Ref.GetRotation().RotateVector(FVector(0.f, Door.InSign, 0.f));
		const float S = FVector::DotProduct(By->GetActorLocation() - Ref.GetLocation(), InW) >= 0.f ? 1.f : -1.f;
		Door.Sign = -S * Door.InSign;
	}
	Door.Target = 1.f;
}

void ASuburbHouse::SetGarageDoorsOpen(bool bOpen)
{
	for (FHouseDoor& Door : Doors)
	{
		if (Door.Kind == EHouseDoorKind::Garage)
		{
			Door.Target = bOpen ? 1.f : 0.f;
		}
	}
}

void ASuburbHouse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APawn* Player = CachedPlayer.Get();
	if (!Player)
	{
		Player = UGameplayStatics::GetPlayerPawn(this, 0);
		CachedPlayer = Player;
	}
	const bool bPlayerNear = Player && FVector::DistSquared2D(Player->GetActorLocation(), GetActorLocation()) < FMath::Square(W + D + 1500.f);

	for (FHouseDoor& Door : Doors)
	{
		if (!Door.Pivot)
		{
			continue;
		}
		if (Door.Kind == EHouseDoorKind::CatFlap)
		{
			bool bNear = false;
			if (bPlayerNear)
			{
				const FTransform Ref = ClosedWorld(Door);
				const FVector FlapCenter = Ref.GetLocation() - FVector(0.f, 0.f, 28.f);
				const FVector ToPlayer = Player->GetActorLocation() - FlapCenter;
				bNear = ToPlayer.Size() < 75.f;
				if (bNear && Door.Alpha < 0.15f)
				{
					const FVector InW = Ref.GetRotation().RotateVector(FVector(0.f, Door.InSign, 0.f));
					const float S = FVector::DotProduct(ToPlayer, InW) >= 0.f ? 1.f : -1.f;
					Door.Sign = -S * Door.InSign;
				}
			}
			Door.Target = bNear ? 1.f : 0.f;
		}

		if (FMath::IsNearlyEqual(Door.Alpha, Door.Target, 0.001f))
		{
			continue;
		}
		float Speed = 5.f;
		switch (Door.Kind)
		{
		case EHouseDoorKind::Garage: Speed = 2.2f; break;
		case EHouseDoorKind::CatFlap: Speed = 9.f; break;
		default: break;
		}
		Door.Alpha = FMath::FInterpTo(Door.Alpha, Door.Target, DeltaSeconds, Speed);
		if (FMath::IsNearlyEqual(Door.Alpha, Door.Target, 0.003f))
		{
			Door.Alpha = Door.Target;
		}

		const FQuat Closed = Door.ClosedRotation.Quaternion();
		switch (Door.Kind)
		{
		case EHouseDoorKind::Hinged:
			Door.Pivot->SetRelativeRotation(Closed * FQuat(FVector::UpVector, FMath::DegreesToRadians(Door.Sign * 95.f * Door.Alpha)));
			break;
		case EHouseDoorKind::Sliding:
			Door.Pivot->SetRelativeLocation(Door.ClosedLocation + Closed.RotateVector(FVector(-Door.Travel * Door.Alpha, 0.f, 0.f)));
			break;
		case EHouseDoorKind::Garage:
			if (Door.Parts.Num() == 0)
			{
				Door.Pivot->SetRelativeRotation(Closed * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Door.InSign * 88.f * Door.Alpha)));
				break;
			}
			// Each section slides up its track by the same distance; above the opening the track bends (radius R)
			// and runs flat into the garage, so the door rolls up under the ceiling.
			for (int32 k = 0; k < Door.Parts.Num(); ++k)
			{
				if (!Door.Parts[k]) continue;
				const float R = 35.f;
				const float Depth = -Door.PartClosed[k].Z - Door.OpenHeight * Door.Alpha;   // below the top of the opening
				FVector Loc;
				float Angle;
				if (Depth >= 0.f)
				{
					Loc = FVector(0.f, 0.f, -Depth);
					Angle = 0.f;
				}
				else
				{
					const float U = -Depth, Bend = HALF_PI * R;
					if (U < Bend)
					{
						Angle = U / R;
						Loc = FVector(0.f, Door.InSign * (R - R * FMath::Cos(Angle)), R * FMath::Sin(Angle));
					}
					else
					{
						Angle = HALF_PI;
						Loc = FVector(0.f, Door.InSign * (R + (U - Bend)), R);
					}
				}
				Door.Parts[k]->SetRelativeLocationAndRotation(Loc, FQuat(FVector::ForwardVector, Door.InSign * Angle));
			}
			break;
		case EHouseDoorKind::CatFlap:
			Door.Pivot->SetRelativeRotation(Closed * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Door.Sign * 75.f * Door.Alpha)));
			break;
		default:
			break;
		}
	}
}
