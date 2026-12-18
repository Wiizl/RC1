#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SuburbHUD.generated.h"

/** Draws the controls hint and the "[E] Open door" style prompt above the nearest door. */
UCLASS()
class RC1_API ASuburbHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
