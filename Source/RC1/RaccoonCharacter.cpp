#include "RaccoonCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "RCInteractable.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CapsuleRadius = 20.f;
	constexpr float CapsuleHalfHeight = 40.f;
	constexpr float CrouchHalfHeight = 24.f;
	constexpr float WalkSpeed = 300.f;
	constexpr float RunSpeed = 560.f;
}

ARaccoonCharacter::ARaccoonCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 720.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = 170.f;
	Move->MinAnalogWalkSpeed = 20.f;
	Move->BrakingDecelerationWalking = 2000.f;
	Move->JumpZVelocity = 450.f;
	Move->AirControl = 0.6f;
	Move->MaxStepHeight = 30.f;
	Move->PerchRadiusThreshold = 6.f;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(CrouchHalfHeight);
	Move->bCanWalkOffLedgesWhenCrouching = true;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (MeshFinder.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshFinder.Object);
	}
	if (AnimFinder.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimFinder.Class);
	}
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -CapsuleHalfHeight), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetRelativeScale3D(FVector(MeshScale));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	CameraBoom->TargetArmLength = 270.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 14.f;
	CameraBoom->ProbeChannel = ECC_Camera;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(85.f);
}

void ARaccoonCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetMesh()->SetRelativeScale3D(FVector(MeshScale));
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetControlRotation(FRotator(-12.f, GetActorRotation().Yaw, 0.f));
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

void ARaccoonCharacter::BuildInput()
{
	if (InputContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		return A;
	};
	MoveAction = MakeAction(TEXT("IA_RMove"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_RLook"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_RJump"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(TEXT("IA_RInteract"), EInputActionValueType::Boolean);
	CrouchAction = MakeAction(TEXT("IA_RCrouch"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_RSprint"), EInputActionValueType::Boolean);

	InputContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Raccoon"));

	auto MapMove = [this](const FKey& Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = InputContext->MapKey(MoveAction, Key);
		if (bSwizzle)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(this));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::A, false, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::Up, true, false);
	MapMove(EKeys::Down, true, true);
	MapMove(EKeys::Left, false, true);
	MapMove(EKeys::Right, false, false);
	InputContext->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(this));

	{
		// Inverted Y (mouse up looks down), as requested.
		InputContext->MapKey(LookAction, EKeys::Mouse2D);
	}
	{
		FEnhancedActionKeyMapping& Stick = InputContext->MapKey(LookAction, EKeys::Gamepad_Right2D);
		Stick.Modifiers.Add(NewObject<UInputModifierDeadZone>(this));
		UInputModifierNegate* NegY = NewObject<UInputModifierNegate>(this);
		NegY->bX = false;
		NegY->bY = true;
		NegY->bZ = false;
		Stick.Modifiers.Add(NegY);
		UInputModifierScalar* Scale = NewObject<UInputModifierScalar>(this);
		Scale->Scalar = FVector(2.5f, 2.5f, 1.f);
		Stick.Modifiers.Add(Scale);
	}

	InputContext->MapKey(JumpAction, EKeys::SpaceBar);
	InputContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	InputContext->MapKey(InteractAction, EKeys::E);
	InputContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	InputContext->MapKey(CrouchAction, EKeys::C);
	InputContext->MapKey(CrouchAction, EKeys::LeftControl);
	InputContext->MapKey(CrouchAction, EKeys::Gamepad_FaceButton_Right);
	InputContext->MapKey(SprintAction, EKeys::LeftShift);
	InputContext->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
}

void ARaccoonCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BuildInput();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(InputContext, 0);
		}
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARaccoonCharacter::Move);
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ARaccoonCharacter::Look);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ARaccoonCharacter::Interact);
		Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &ARaccoonCharacter::ToggleCrouch);
		Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ARaccoonCharacter::SprintOn);
		Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ARaccoonCharacter::SprintOff);
	}
}

void ARaccoonCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Basis(YawRotation);
	AddMovementInput(Basis.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(Basis.GetUnitAxis(EAxis::Y), Input.X);
}

void ARaccoonCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

void ARaccoonCharacter::Interact()
{
	if (IRCInteractable* Target = Cast<IRCInteractable>(FocusActor))
	{
		if (Target->IsInteractive(FocusIndex))
		{
			Target->Interact(FocusIndex, this);
		}
	}
}

void ARaccoonCharacter::ToggleCrouch()
{
	if (bIsCrouched || GetCharacterMovement()->bWantsToCrouch)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ARaccoonCharacter::SprintOn()
{
	bSprint = true;
}

void ARaccoonCharacter::SprintOff()
{
	bSprint = false;
}

void ARaccoonCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	GetCharacterMovement()->MaxWalkSpeed = bSprint ? RunSpeed : WalkSpeed;

	// Placeholder crawl pose: squash the mannequin while crouched.
	CrouchBlend = FMath::FInterpTo(CrouchBlend, bIsCrouched ? 1.f : 0.f, DeltaSeconds, 12.f);
	GetMesh()->SetRelativeScale3D(FVector(MeshScale, MeshScale, MeshScale * FMath::Lerp(1.f, 0.58f, CrouchBlend)));

	// Hide the body when the camera is squeezed right up against it.
	const float CamDist = FVector::Dist(Camera->GetComponentLocation(), CameraBoom->GetComponentLocation());
	GetMesh()->SetVisibility(CamDist > 38.f);

	// Find the nearest interactable (doors first, then hints like cat flaps and open windows).
	FocusActor = nullptr;
	FocusIndex = INDEX_NONE;
	TArray<UPrimitiveComponent*> Overlaps;
	GetCapsuleComponent()->GetOverlappingComponents(Overlaps);
	float BestScore = TNumericLimits<float>::Max();
	const FVector Here = GetActorLocation();
	const FVector Facing = Controller ? FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f).Vector() : GetActorForwardVector();
	for (UPrimitiveComponent* Comp : Overlaps)
	{
		if (!Comp || !(Comp->ComponentHasTag(IRCInteractable::InteractTag) || Comp->ComponentHasTag(IRCInteractable::HintTag)))
		{
			continue;
		}
		IRCInteractable* House = Cast<IRCInteractable>(Comp->GetOwner());
		const int32 Index = House ? House->FindInteraction(Comp) : INDEX_NONE;
		if (Index == INDEX_NONE)
		{
			continue;
		}
		const FVector To = Comp->GetComponentLocation() - Here;
		float Score = To.Size2D() - FVector::DotProduct(To.GetSafeNormal2D(), Facing) * 60.f;
		if (!House->IsInteractive(Index))
		{
			Score += 10000.f;
		}
		if (Score < BestScore)
		{
			BestScore = Score;
			FocusActor = Comp->GetOwner();
			FocusIndex = Index;
		}
	}
}
