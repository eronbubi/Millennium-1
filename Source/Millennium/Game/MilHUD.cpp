#include "Game/MilHUD.h"

#include "Characters/MilEnemyCharacter.h"
#include "Characters/MilPlayerCharacter.h"
#include "Core/MilGameplayTags.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MilGameMode.h"
#include "Game/MilRunState.h"
#include "Story/MilDialoguePlayer.h"

namespace
{
	const FLinearColor ColorBack(0.02f, 0.02f, 0.02f, 0.75f);
	const FLinearColor ColorHealth(0.62f, 0.08f, 0.07f, 1.f);
	const FLinearColor ColorStamina(0.20f, 0.55f, 0.22f, 1.f);
	const FLinearColor ColorEnemy(0.75f, 0.12f, 0.10f, 1.f);
	const FLinearColor ColorEcho(0.55f, 0.75f, 1.f, 1.f);
	const FLinearColor ColorText(0.92f, 0.90f, 0.85f, 1.f);
	const FLinearColor ColorMuted(0.72f, 0.72f, 0.72f, 1.f);
	const FLinearColor ColorSpeaker(0.86f, 0.74f, 0.45f, 1.f);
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
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// Enemy health bars and the lock-on marker.
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		const AMilCharacterBase* Character = *It;
		if (Character == Player || Character->IsDead())
		{
			continue;
		}

		const FVector Screen = Project(Character->GetActorLocation() + FVector(0.f, 0.f, 125.f));
		if (Screen.Z <= 0.f)
		{
			continue;
		}

		if (Character->Team != EMilTeam::Order)
		{
			// Friends get their name instead of a health bar.
			DrawLabel(Character->DisplayName.ToString(), Screen.X, Screen.Y - 6.f, ColorSpeaker, 1.1f, true);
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

	// Top centre: the boss, once he has noticed Eskil.
	for (TActorIterator<AMilEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AMilEnemyCharacter* Boss = *It;
		if (Boss->bIsBoss && !Boss->IsDead() && Boss->CombatTarget.IsValid())
		{
			const float BossWidth = 520.f;
			const float BossX = (Width - BossWidth) * 0.5f;
			DrawRect(ColorBack, BossX - 12.f, 58.f, BossWidth + 24.f, 64.f);
			DrawLabel(Boss->DisplayName.ToString(), Width * 0.5f, 64.f, ColorSpeaker, 1.5f, true);
			DrawBar(BossX, 100.f, BossWidth, 12.f, Boss->GetHealth() / FMath::Max(1.f, Boss->GetMaxHealth()), ColorEnemy, ColorBack);
			break;
		}
	}

	const UMilRunState* RunState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr;

	// Top right: quest tracker, with the wave counter of the graybox above it.
	float RightY = 32.f;
	const float RightX = Width - 400.f;
	if (const AMilGameMode* GameMode = GetWorld()->GetAuthGameMode<AMilGameMode>())
	{
		if (GameMode->bSpawnWaves)
		{
			DrawRect(ColorBack, RightX - 12.f, RightY, 372.f, 34.f);
			DrawLabel(FString::Printf(TEXT("Wave %d   Enemies %d"), GameMode->GetWaveNumber(), GameMode->GetAliveEnemyCount()), RightX, RightY + 6.f, ColorMuted, 1.2f);
			RightY += 40.f;
		}
	}

	FText QuestTitle;
	FText QuestObjective;
	if (RunState && RunState->GetTrackedQuest(QuestTitle, QuestObjective))
	{
		DrawRect(ColorBack, RightX - 12.f, RightY, 372.f, 64.f);
		DrawLabel(QuestTitle.ToString(), RightX, RightY + 6.f, ColorSpeaker, 1.3f);
		DrawLabel(QuestObjective.ToString(), RightX, RightY + 34.f, ColorText, 1.2f);
	}

	// Bottom centre: subtitle of the running dialogue.
	if (const UMilDialoguePlayer* Dialogue = GetWorld()->GetSubsystem<UMilDialoguePlayer>())
	{
		if (Dialogue->IsPlaying())
		{
			const FString Speaker = Dialogue->GetSpeaker().IsNone() ? FString() : Dialogue->GetSpeaker().ToString() + TEXT(":  ");
			const FString Line = Dialogue->GetText().ToString();
			const float Scale = 1.5f;

			float SpeakerWidth = 0.f;
			float LineWidth = 0.f;
			float TextHeight = 0.f;
			GetTextSize(Speaker, SpeakerWidth, TextHeight, Font, Scale);
			GetTextSize(Line, LineWidth, TextHeight, Font, Scale);

			const float Total = SpeakerWidth + LineWidth;
			const float X = (Width - Total) * 0.5f;
			const float Y = Height - 150.f;
			DrawRect(ColorBack, X - 18.f, Y - 10.f, Total + 36.f, TextHeight + 20.f);
			DrawText(Speaker, ColorSpeaker, X, Y, Font, Scale);
			DrawText(Line, ColorText, X + SpeakerWidth, Y, Font, Scale);
		}
	}

	if (!Player)
	{
		return;
	}

	// Top left: Eskil's health and stamina.
	const float BarX = 40.f;
	const float BarY = 40.f;
	DrawBar(BarX, BarY, 360.f, 16.f, Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()), ColorHealth, ColorBack);
	DrawBar(BarX, BarY + 26.f, 300.f, 10.f, Player->GetStamina() / FMath::Max(1.f, Player->GetMaxStamina()), ColorStamina, ColorBack);

	// Bottom left: the echoes Eskil has remembered, ready or with seconds left.
	struct FEchoRow
	{
		const TCHAR* Key;
		const TCHAR* Name;
		FGameplayTag Cooldown;
	};
	const FEchoRow Rows[] = {
		{ TEXT("Q"), TEXT("Hale"), MilTags::Cooldown_Echo_Hale },
		{ TEXT("E"), TEXT("Runa"), MilTags::Cooldown_Echo_Runa },
	};

	TArray<const FEchoRow*> Unlocked;
	for (const FEchoRow& Row : Rows)
	{
		if (!RunState || RunState->IsEchoUnlocked(Row.Name))
		{
			Unlocked.Add(&Row);
		}
	}

	if (Unlocked.Num() > 0)
	{
		const float RowHeight = 32.f;
		const float PanelHeight = Unlocked.Num() * RowHeight + 12.f;
		const float PanelY = Height - 28.f - PanelHeight;
		DrawRect(ColorBack, BarX - 12.f, PanelY, 190.f, PanelHeight);

		for (int32 Index = 0; Index < Unlocked.Num(); ++Index)
		{
			const FEchoRow& Row = *Unlocked[Index];
			const float Remaining = Player->GetCooldownRemaining(Row.Cooldown);
			const FString Text = Remaining > 0.f
				? FString::Printf(TEXT("[%s] %s  %.0f"), Row.Key, Row.Name, FMath::CeilToFloat(Remaining))
				: FString::Printf(TEXT("[%s] %s"), Row.Key, Row.Name);
			DrawLabel(Text, BarX, PanelY + 8.f + Index * RowHeight, Remaining > 0.f ? ColorMuted : ColorEcho, 1.4f);
		}
	}

	if (Player->IsDead())
	{
		DrawLabel(TEXT("YOU FELL"), Width * 0.5f, Height * 0.42f, ColorHealth, 3.f, true);
	}
}
