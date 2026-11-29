#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MilHUD.generated.h"

/**
 * Graybox HUD drawn directly on the canvas: Eskil's health and stamina, echo
 * cooldowns, health bars above enemies, the lock-on marker and status text.
 * It will be replaced by a designed interface for the vertical slice.
 */
UCLASS()
class MILLENNIUM_API AMilHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Fill, const FLinearColor& Back);
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.f, bool bCentered = false);
};
