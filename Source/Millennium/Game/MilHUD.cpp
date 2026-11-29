#include "Game/MilHUD.h"

#include "Characters/MilPlayerCharacter.h"
#include "Core/MilGameplayTags.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MilGameMode.h"

namespace
{
	const FLinearColor ColorBack(0.02f, 0.02f, 0.02f, 0.75f);
	const FLinearColor ColorHealth(0.62f, 0.08f, 0.07f, 1.f);
	const FLinearColor ColorStamina(0.20f, 0.55f, 0.22f, 1.f);
	const FLinearColor ColorEnemy(0.75f, 0.12f, 0.10f, 1.f);
	const FLinearColor ColorEcho(0.55f, 0.75f, 1.f, 1.f);
	const FLinearColor ColorText(0.92f, 0.90f, 0.85f, 1.f);
	const FLinearColor ColorMuted(0.72f, 0.72f, 0.72f, 1.f);
}

void AMilHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Fill, const FLinearColor& Back)
{
	DrawRect(Back, X - 2.f, Y - 2.f, Width + 4.f, Height + 4.f);
	DrawRect(Fill, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
}

void AMilHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentered)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	if (bCentered)
	{
		float TextWidth = 0.f;
		float TextHeight = 0.f;
		GetTextSize(Text, TextWidth, TextHeight, Font, Scale);
		X -= TextWidth * 0.5f;
	}
	DrawText(Text, Color, X, Y, Font, Scale);
}

void AMilHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const AMilPlayerCharacter* Player = Cast<AMilPlayerCharacter>(GetOwningPawn());
	const float Width = Canvas->SizeX;
	const float Height = Canvas->SizeY;

	// Enemy health bars and the lock-on marker.
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		const AMilCharacterBase* Character = *It;
		if (Character == Player || Character->IsDead() || Character->Team != EMilTeam::Order)
		{
			continue;
		}

		const FVector Screen = Project(Character->GetActorLocation() + FVector(0.f, 0.f, 125.f));
		if (Screen.Z <= 0.f)
		{
			continue;
		}

		const float BarWidth = 90.f;
		DrawBar(Screen.X - BarWidth * 0.5f, Screen.Y, BarWidth, 6.f, Character->GetHealth() / FMath::Max(1.f, Character->GetMaxHealth()), ColorEnemy, ColorBack);

		if (Player && Player->GetLockTarget() == Character)
		{
			const FVector Chest = Project(Character->GetActorLocation() + FVector(0.f, 0.f, 30.f));
			DrawRect(ColorText, Chest.X - 4.f, Chest.Y - 4.f, 8.f, 8.f);
		}
	}

	if (!Player)
	{
		return;
	}

	// Eskil's values.
	const float BarX = 40.f;
	const float BarY = 40.f;
	DrawBar(BarX, BarY, 360.f, 16.f, Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()), ColorHealth, ColorBack);
	DrawBar(BarX, BarY + 26.f, 300.f, 10.f, Player->GetStamina() / FMath::Max(1.f, Player->GetMaxStamina()), ColorStamina, ColorBack);

	// Echoes: ready or seconds left.
	const float HaleCooldown = Player->GetCooldownRemaining(MilTags::Cooldown_Echo_Hale);
	const float RunaCooldown = Player->GetCooldownRemaining(MilTags::Cooldown_Echo_Runa);
	const FString HaleText = HaleCooldown > 0.f ? FString::Printf(TEXT("[Q] Hale  %.0f"), FMath::CeilToFloat(HaleCooldown)) : FString(TEXT("[Q] Hale"));
	const FString RunaText = RunaCooldown > 0.f ? FString::Printf(TEXT("[E] Runa  %.0f"), FMath::CeilToFloat(RunaCooldown)) : FString(TEXT("[E] Runa"));
	DrawRect(ColorBack, BarX - 12.f, Height - 104.f, 190.f, 76.f);
	DrawLabel(HaleText, BarX, Height - 96.f, HaleCooldown > 0.f ? ColorMuted : ColorEcho, 1.4f);
	DrawLabel(RunaText, BarX, Height - 64.f, RunaCooldown > 0.f ? ColorMuted : ColorEcho, 1.4f);

	if (const AMilGameMode* GameMode = GetWorld()->GetAuthGameMode<AMilGameMode>())
	{
		DrawRect(ColorBack, Width - 272.f, 32.f, 232.f, 34.f);
		DrawLabel(FString::Printf(TEXT("Wave %d   Footmen %d"), GameMode->GetWaveNumber(), GameMode->GetAliveEnemyCount()), Width - 260.f, 38.f, ColorText, 1.2f);
	}

	if (Player->IsDead())
	{
		DrawLabel(TEXT("YOU FELL"), Width * 0.5f, Height * 0.42f, ColorHealth, 3.f, true);
	}
}
