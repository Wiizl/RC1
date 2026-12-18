#include "AutoSlidingDoor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

AAutoSlidingDoor::AAutoSlidingDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;
	auto Mesh = [&](const TCHAR* Name, USceneComponent* Parent, bool bShadow)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(Cube.Object);
		C->SetCollisionProfileName(TEXT("BlockAll"));
		C->SetCastShadow(bShadow);
		return C;
	};
	LeafL = CreateDefaultSubobject<USceneComponent>(TEXT("LeafL"));
	LeafL->SetupAttachment(Root);
	LeafR = CreateDefaultSubobject<USceneComponent>(TEXT("LeafR"));
	LeafR->SetupAttachment(Root);
	LeafL->SetMobility(EComponentMobility::Movable);
	LeafR->SetMobility(EComponentMobility::Movable);
	GlassL = Mesh(TEXT("GlassL"), LeafL, false);
	GlassR = Mesh(TEXT("GlassR"), LeafR, false);
	FrameL = Mesh(TEXT("FrameL"), LeafL, true);
	FrameR = Mesh(TEXT("FrameR"), LeafR, true);
	Header = Mesh(TEXT("Header"), Root, true);
	Header->SetMobility(EComponentMobility::Static);
	for (UStaticMeshComponent* C : { GlassL.Get(), GlassR.Get(), FrameL.Get(), FrameR.Get() })
	{
		C->SetMobility(EComponentMobility::Movable);
	}
}

void AAutoSlidingDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const float Leaf = Width * 0.5f;
	// Leaves: a glass pane with a dark rail along the bottom (the frame material).
	for (int32 S = 0; S < 2; ++S)
	{
		UStaticMeshComponent* G = S == 0 ? GlassL : GlassR;
		UStaticMeshComponent* F = S == 0 ? FrameL : FrameR;
		G->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f + 8.f));
		G->SetRelativeScale3D(FVector((Leaf - 4.f) / 100.f, 0.03f, (Height - 16.f) / 100.f));
		F->SetRelativeLocation(FVector(0.f, 0.f, 9.f));
		F->SetRelativeScale3D(FVector((Leaf - 4.f) / 100.f, 0.05f, 0.18f));
		if (GlassMaterial) G->SetMaterial(0, GlassMaterial);
		if (FrameMaterial) F->SetMaterial(0, FrameMaterial);
	}
	Header->SetRelativeLocation(FVector(0.f, 0.f, Height + 12.f));
	Header->SetRelativeScale3D(FVector((Width + 30.f) / 100.f, 0.3f, 0.24f));
	if (FrameMaterial) Header->SetMaterial(0, FrameMaterial);
	Place();
}

void AAutoSlidingDoor::Place()
{
	const float Leaf = Width * 0.5f;
	const float Open = Leaf - 12.f;
	// Leaves slide outward and a few cm apart in depth so they pass each other cleanly.
	LeafL->SetRelativeLocation(FVector(-Leaf * 0.5f - Open * Alpha, -3.f, 0.f));
	LeafR->SetRelativeLocation(FVector(Leaf * 0.5f + Open * Alpha, 3.f, 0.f));
}

void AAutoSlidingDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	CheckTimer -= DeltaSeconds;
	if (CheckTimer <= 0.f)
	{
		CheckTimer = 0.15f;
		bWantOpen = false;
		const FVector Here = GetActorLocation();
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Here + FVector(0, 0, 100.f)) < FMath::Square(OpenRadius))
			{
				bWantOpen = true;
				break;
			}
		}
	}
	const float Target = bWantOpen ? 1.f : 0.f;
	if (!FMath::IsNearlyEqual(Alpha, Target, 0.001f))
	{
		Alpha = FMath::FInterpConstantTo(Alpha, Target, DeltaSeconds, 1.f / FMath::Max(0.05f, OpenTime));
		Place();
	}
}
