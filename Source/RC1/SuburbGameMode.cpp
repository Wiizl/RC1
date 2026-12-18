#include "SuburbGameMode.h"

#include "RaccoonCharacter.h"
#include "SuburbHUD.h"

ASuburbGameMode::ASuburbGameMode()
{
	DefaultPawnClass = ARaccoonCharacter::StaticClass();
	HUDClass = ASuburbHUD::StaticClass();
}
