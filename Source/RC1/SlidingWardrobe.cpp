#include "SlidingWardrobe.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* LoadMat(const TCHAR* Path)
	{
		return LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

ASlidingWardrobe::ASlidingWardrobe()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Back = MakePart(TEXT("Back"), Root, true);
	LeftSide = MakePart(TEXT("LeftSide"), Root, true);
	RightSide = MakePart(TEXT("RightSide"), Root, true);
	Top = MakePart(TEXT("Top"), Root, true);
	Plinth = MakePart(TEXT("Plinth"), Root, true);
	Shelf = MakePart(TEXT("Shelf"), Root, true);
	Rail = MakePart(TEXT("Rail"), Root, false);
	LeftDoor = MakePart(TEXT("LeftDoor"), Root, true);
	RightDoor = MakePart(TEXT("RightDoor"), Root, true);
	LeftHandle = MakePart(TEXT("LeftHandle"), Root, false);
	RightHandle = MakePart(TEXT("RightHandle"), Root, false);
	Mirror = MakePart(TEXT("Mirror"), Root, false);
	for (int32 i = 0; i < 5; ++i)
	{
		Clothes.Add(MakePart(*FString::Printf(TEXT("Clothes%d"), i), Root, false));
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Rail->SetStaticMesh(Cyl.Object);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Trigger->ComponentTags.Add(IRCInteractable::InteractTag);
}

UStaticMeshComponent* ASlidingWardrobe::MakePart(const TCHAR* Name, USceneComponent* Parent, bool bCollide)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(Cube.Object);
	Part->SetCollisionProfileName(bCollide ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Part->SetGenerateOverlapEvents(false);
	return Part;
}

void ASlidingWardrobe::Place(UStaticMeshComponent* Part, const FVector& Center, const FVector& Size, UMaterialInterface* Material)
{
	Part->SetRelativeLocation(Center);
	Part->SetRelativeScale3D(Size / 100.f);
	if (Material)
	{
		Part->SetMaterial(0, Material);
	}
}

void ASlidingWardrobe::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Starter Content materials by default; the Blueprint can override any of them.
	if (!BodyMaterial) BodyMaterial = LoadMat(TEXT("/Game/StarterContent/Materials/M_Wood_Walnut.M_Wood_Walnut"));
	if (!DoorMaterial) DoorMaterial = LoadMat(TEXT("/Game/StarterContent/Materials/M_Wood_Oak.M_Wood_Oak"));
	if (!MirrorMaterial) MirrorMaterial = LoadMat(TEXT("/Game/StarterContent/Materials/M_Metal_Chrome.M_Metal_Chrome"));
	if (!MetalMaterial) MetalMaterial = LoadMat(TEXT("/Game/StarterContent/Materials/M_Metal_Brushed_Nickel.M_Metal_Brushed_Nickel"));

	const float W = Width, H = Height, D = Depth;
	const float P = 2.5f;
	Place(Back, FVector(0.f, D * 0.5f - 1.f, H * 0.5f), FVector(W, 2.f, H), BodyMaterial);
	Place(LeftSide, FVector(-W * 0.5f + P * 0.5f, 0.f, H * 0.5f), FVector(P, D, H), BodyMaterial);
	Place(RightSide, FVector(W * 0.5f - P * 0.5f, 0.f, H * 0.5f), FVector(P, D, H), BodyMaterial);
	Place(Top, FVector(0.f, 0.f, H - P * 0.5f), FVector(W, D, P), BodyMaterial);
	Place(Plinth, FVector(0.f, 2.f, 4.f), FVector(W - 2.f * P, D - 4.f, 8.f), BodyMaterial);
	Place(Shelf, FVector(0.f, 3.f, H - 38.f), FVector(W - 2.f * P, D - 8.f, P), BodyMaterial);
	Rail->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Place(Rail, FVector(0.f, 3.f, H - 55.f), FVector(3.f, 3.f, W - 2.f * P), MetalMaterial);

	// Clothes on hangers.
	static const FLinearColor ClothColors[] = {
		FLinearColor(0.15f, 0.2f, 0.45f), FLinearColor(0.6f, 0.12f, 0.1f), FLinearColor(0.85f, 0.82f, 0.75f),
		FLinearColor(0.2f, 0.35f, 0.2f), FLinearColor(0.08f, 0.08f, 0.09f) };
	UMaterialInterface* Basic = LoadMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	for (int32 i = 0; i < Clothes.Num(); ++i)
	{
		const float X = -W * 0.5f + (i + 0.75f) * (W - 10.f) / (Clothes.Num() + 0.5f);
		const float Len = 80.f + (i % 3) * 18.f;
		Place(Clothes[i], FVector(X, 3.f, H - 58.f - Len * 0.5f), FVector(5.f, D * 0.7f, Len), nullptr);
		if (Basic)
		{
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Basic, this);
			Mid->SetVectorParameterValue(TEXT("Color"), ClothColors[i % 5]);
			Clothes[i]->SetMaterial(0, Mid);
		}
	}

	// Two doors on separate tracks; the left (outer) one slides across in front of the right one.
	const float DW = W * 0.5f + 2.f;
	const float DH = H - 12.f;
	LeftDoorClosed = FVector(-W * 0.25f + 1.f, -D * 0.5f - 2.f, 8.f + DH * 0.5f);
	Place(LeftDoor, LeftDoorClosed, FVector(DW, 2.f, DH), DoorMaterial);
	Place(RightDoor, FVector(W * 0.25f - 1.f, -D * 0.5f + 1.f, 8.f + DH * 0.5f), FVector(DW, 2.f, DH), DoorMaterial);
	Place(Mirror, FVector(W * 0.25f - 1.f, -D * 0.5f - 0.2f, 8.f + DH * 0.5f), FVector(DW - 22.f, 0.6f, DH - 50.f), MirrorMaterial);
	Place(LeftHandle, LeftDoorClosed + FVector(DW * 0.5f - 6.f, -1.8f, 0.f), FVector(2.f, 1.5f, 40.f), MetalMaterial);
	Place(RightHandle, FVector(W * 0.25f - 1.f - DW * 0.5f + 6.f, -D * 0.5f - 0.3f, 8.f + DH * 0.5f), FVector(2.f, 1.5f, 40.f), MetalMaterial);
	SlideDistance = W * 0.5f - 6.f;

	Trigger->SetRelativeLocation(FVector(0.f, -D * 0.5f - 55.f, 80.f));
	Trigger->SetBoxExtent(FVector(W * 0.5f + 25.f, 65.f, 80.f));

	Alpha = 0.f;
	bOpen = false;
}

void ASlidingWardrobe::ToggleDoors()
{
	// Remember the closed pose from the doors themselves: a wardrobe placed in the level is copied into play
	// without rerunning OnConstruction, so values computed there (not saved) would be zero.
	if (!bOpen && Alpha <= 0.f)
	{
		LeftDoorClosed = LeftDoor->GetRelativeLocation();
		SlideDistance = Width * 0.5f - 6.f;
	}
	bOpen = !bOpen;
	SetActorTickEnabled(true);
}

int32 ASlidingWardrobe::FindInteraction(const UPrimitiveComponent* InTrigger) const
{
	return InTrigger == Trigger ? 0 : INDEX_NONE;
}

FString ASlidingWardrobe::GetPrompt(int32 Index) const
{
	return bOpen ? TEXT("[E]  Close wardrobe") : TEXT("[E]  Open wardrobe");
}

FVector ASlidingWardrobe::GetPromptLocation(int32 Index) const
{
	return GetActorTransform().TransformPosition(FVector(0.f, -Depth * 0.5f - 10.f, Height + 20.f));
}

void ASlidingWardrobe::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = bOpen ? 1.f : 0.f;
	Alpha = FMath::FInterpTo(Alpha, Target, DeltaSeconds, 5.f);
	if (FMath::IsNearlyEqual(Alpha, Target, 0.002f))
	{
		Alpha = Target;
		SetActorTickEnabled(false);
	}
	const FVector Offset(SlideDistance * Alpha, 0.f, 0.f);
	LeftDoor->SetRelativeLocation(LeftDoorClosed + Offset);
	LeftHandle->SetRelativeLocation(LeftDoorClosed + FVector(LeftDoor->GetRelativeScale3D().X * 50.f - 6.f, -1.8f, 0.f) + Offset);
}
