#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RaccoonCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Raccoon-sized third-person character (placeholder: the UE mannequin scaled down).
 * WASD + mouse, Space jump, Shift sprint, C / Ctrl crawl (to fit through cat flaps), E interact.
 * The spring arm collides with walls and ceilings, so the camera moves in close in tight spaces.
 */
UCLASS()
class RC1_API ARaccoonCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARaccoonCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaSeconds) override;

	/** The interactable (house door, wardrobe...) the player is focused on, for the HUD. */
	AActor* GetFocusActor() const { return FocusActor; }
	int32 GetFocusIndex() const { return FocusIndex; }

	UPROPERTY(EditAnywhere, Category = "Raccoon")
	float MeshScale = 0.45f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

private:
	void BuildInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void ToggleCrouch();
	void SprintOn();
	void SprintOff();

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> InputContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient) TObjectPtr<AActor> FocusActor;

	int32 FocusIndex = INDEX_NONE;
	bool bSprint = false;
	float CrouchBlend = 0.f;
};
