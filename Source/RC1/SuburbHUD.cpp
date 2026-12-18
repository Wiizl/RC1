#include "SuburbHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "RaccoonCharacter.h"
#include "RCInteractable.h"

void ASuburbHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	DrawText(TEXT("WASD move   Mouse look   Space jump   Shift run   C crawl   E interact"), FLinearColor(1.f, 1.f, 1.f, 0.7f), 24.f, 20.f, Font, 1.0f);

	const ARaccoonCharacter* Player = Cast<ARaccoonCharacter>(GetOwningPawn());
	IRCInteractable* House = Player ? Cast<IRCInteractable>(Player->GetFocusActor()) : nullptr;
	if (!House)
	{
		return;
	}
	const int32 Index = Player->GetFocusIndex();
	const FString Prompt = House->GetPrompt(Index);
	if (Prompt.IsEmpty())
	{
		return;
	}

	FVector Screen = Project(House->GetPromptLocation(Index));
	float X, Y;
	const float Scale = 1.4f;
	float W = 0.f, H = 0.f;
	GetTextSize(Prompt, W, H, Font, Scale);
	if (Screen.Z <= 0.f || Screen.X < 0.f || Screen.Y < 0.f || Screen.X > Canvas->ClipX || Screen.Y > Canvas->ClipY)
	{
		// Off screen: show it near the bottom center instead.
		X = Canvas->ClipX * 0.5f - W * 0.5f;
		Y = Canvas->ClipY * 0.78f;
	}
	else
	{
		X = FMath::Clamp(Screen.X - W * 0.5f, 10.f, Canvas->ClipX - W - 10.f);
		Y = FMath::Clamp(Screen.Y - H * 0.5f, 10.f, Canvas->ClipY - H - 10.f);
	}
	const bool bAction = House->IsInteractive(Index);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 14.f, Y - 8.f, W + 28.f, H + 16.f);
	DrawText(Prompt, bAction ? FLinearColor(1.f, 0.88f, 0.5f) : FLinearColor(0.75f, 0.9f, 1.f), X, Y, Font, Scale);
}
