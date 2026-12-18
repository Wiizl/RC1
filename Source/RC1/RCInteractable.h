#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RCInteractable.generated.h"

class UPrimitiveComponent;

UINTERFACE(meta = (CannotImplementInterfaceInBlueprint))
class URCInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Something the raccoon can use with E or that shows a hint when nearby. The actor owns trigger
 * components tagged RC_Interact (E action) or RC_Hint (text only); each trigger maps to an index.
 */
class RC1_API IRCInteractable
{
	GENERATED_BODY()

public:
	static const FName InteractTag;
	static const FName HintTag;

	/** Index of the interaction a trigger belongs to, or INDEX_NONE. */
	virtual int32 FindInteraction(const UPrimitiveComponent* Trigger) const = 0;
	virtual bool IsInteractive(int32 Index) const = 0;
	virtual FString GetPrompt(int32 Index) const = 0;
	virtual FVector GetPromptLocation(int32 Index) const = 0;
	virtual void Interact(int32 Index, const AActor* By) = 0;
};
