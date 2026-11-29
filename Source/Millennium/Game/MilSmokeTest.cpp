#include "Game/MilSmokeTest.h"

#include "Characters/MilPlayerCharacter.h"
#include "Core/MilGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MilGameMode.h"
#include "Game/MilRunState.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Millennium.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	/** Seconds before the bot starts, so the level and the first shaders are ready. */
	const float WarmUp = 3.f;

	const TCHAR* ResultName(EMilHitResult Result)
	{
		switch (Result)
		{
		case EMilHitResult::Evaded: return TEXT("Evaded");
		case EMilHitResult::Blocked: return TEXT("Blocked");
		case EMilHitResult::PerfectBlocked: return TEXT("PerfectBlocked");
		case EMilHitResult::GuardBroken: return TEXT("GuardBroken");
		case EMilHitResult::Damaged: return TEXT("Damaged");
		case EMilHitResult::Killed: return TEXT("Killed");
		}
		return TEXT("Unknown");
	}

	FAutoConsoleCommandWithWorldAndArgs GMilSmokeTestCommand(
		TEXT("Mil.SmokeTest"),
		TEXT("Lets a bot fight as Eskil, takes screenshots and quits. Usage: Mil.SmokeTest [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (!World)
			{
				return;
			}
			AMilSmokeTestDriver* Driver = World->SpawnActor<AMilSmokeTestDriver>();
			if (Driver && Args.Num() > 0)
			{
				Driver->Duration = FMath::Clamp(FCString::Atof(*Args[0]), 5.f, 600.f);
			}
			UE_LOG(LogMillennium, Display, TEXT("MIL_SMOKE started duration=%.0f"), Driver ? Driver->Duration : 0.f);
		}));
}

AMilSmokeTestDriver::AMilSmokeTestDriver()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMilSmokeTestDriver::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMilPlayerCharacter* Eskil = Cast<AMilPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Eskil)
	{
		return;
	}

	Elapsed += DeltaSeconds;
	BindNewCharacters();

	// Three early screenshots, then one every ten seconds.
	const float NextShotTime = NextShotIndex < 3 ? 4.f * (NextShotIndex + 1) : 12.f + 10.f * (NextShotIndex - 2);
	if (NextShotIndex < 40 && Elapsed >= NextShotTime)
	{
		TakeShot(FString::Printf(TEXT("%02d"), NextShotIndex + 1));
		++NextShotIndex;
	}

	if (FinishAt >= 0.f)
	{
		if (Elapsed >= FinishAt)
		{
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}

	if (Eskil->IsDead())
	{
		if (!bDeathSeen)
		{
			bDeathSeen = true;
			TakeShot(TEXT("death"));
			WriteSummary(Eskil);
			BeginFinish(2.f);
		}
		return;
	}

	if (Elapsed >= Duration)
	{
		TakeShot(TEXT("final"));
		WriteSummary(Eskil);
		BeginFinish(1.5f);
		return;
	}

	if (Elapsed >= WarmUp)
	{
		DriveBot(*Eskil);
	}
}

void AMilSmokeTestDriver::LoadRoute()
{
	if (bRouteLoaded)
	{
		return;
	}
	bRouteLoaded = true;

	TArray<TPair<FString, FVector>> Points;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("MilRoute")))
		{
			continue;
		}
		for (const FName& Tag : It->Tags)
		{
			const FString Order = Tag.ToString();
			if (Order.StartsWith(TEXT("R")) && Order.Len() > 1 && Order.Mid(1).IsNumeric())
			{
				Points.Emplace(Order, It->GetActorLocation());
			}
		}
	}
	Points.Sort([](const TPair<FString, FVector>& A, const TPair<FString, FVector>& B) { return A.Key < B.Key; });
	for (const TPair<FString, FVector>& Point : Points)
	{
		Route.Add(Point.Value);
	}
	UE_LOG(LogMillennium, Log, TEXT("MIL_SMOKE route points=%d"), Route.Num());
}

void AMilSmokeTestDriver::DriveBot(AMilPlayerCharacter& Eskil)
{
	const double Now = GetWorld()->GetTimeSeconds();

	AMilCharacterBase* Target = Eskil.GetLockTarget();
	if (!Target)
	{
		Eskil.ToggleLockOn();
		Target = Eskil.GetLockTarget();
	}
	if (!Target)
	{
		// Nothing to fight: walk on. A level can lay out a route with actors
		// tagged "MilRoute" plus an order tag such as "R007"; without one the
		// bot heads along +X and drifts back to Y = 0.
		LoadRoute();
		const FVector Location = Eskil.GetActorLocation();
		while (Route.IsValidIndex(RouteIndex + 1)
			&& (FVector::Dist2D(Location, Route[RouteIndex]) < 350.f
				|| FVector::Dist2D(Location, Route[RouteIndex + 1]) < FVector::Dist2D(Route[RouteIndex], Route[RouteIndex + 1])))
		{
			++RouteIndex;
		}

		float Yaw = 0.f;
		float Sideways = FMath::Clamp(-Location.Y / 200.f, -1.f, 1.f);
		if (Route.IsValidIndex(RouteIndex))
		{
			Yaw = (Route[RouteIndex] - Location).GetSafeNormal2D().Rotation().Yaw;
			Sideways = 0.f;
		}
		if (AController* BotController = Eskil.GetController())
		{
			BotController->SetControlRotation(FRotator(-10.f, Yaw, 0.f));
		}
		Eskil.InputMove(FVector2D(Sideways, 1.f));
		return;
	}

	// Is an enemy swinging at Eskil right now?
	bool bThreatened = false;
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		const AMilCharacterBase* Other = *It;
		if (Eskil.IsHostileTo(Other) && !Other->IsDead() && Other->HasStateTag(MilTags::State_Attacking)
			&& FVector::Dist2D(Other->GetActorLocation(), Eskil.GetActorLocation()) < 290.f)
		{
			bThreatened = true;
			break;
		}
	}

	if (bThreatened && Now >= NextDefenseTime)
	{
		NextDefenseTime = Now + 0.7;

		// Rotate through the defences so that every one of them gets exercised.
		const int32 Choice = DefenseIndex++ % 3;
		if (Choice == 0 && Eskil.GetCooldownRemaining(MilTags::Cooldown_Echo_Hale) <= 0.f)
		{
			Eskil.PressAbility(MilTags::Ability_Echo_Hale);
		}
		else if (Choice == 1)
		{
			Eskil.InputMove(FVector2D(0.f, -1.f));
			Eskil.PressAbility(MilTags::Ability_Dodge);
		}
		else
		{
			Eskil.PressAbility(MilTags::Ability_Block);
			BlockReleaseTime = Now + 0.9;
		}
	}

	if (BlockReleaseTime > 0.0)
	{
		if (Now < BlockReleaseTime)
		{
			Eskil.InputMove(FVector2D::ZeroVector);
			return;
		}
		Eskil.ReleaseAbility(MilTags::Ability_Block);
		BlockReleaseTime = 0.0;
	}

	if (Eskil.GetHealth() < 55.f && Eskil.GetCooldownRemaining(MilTags::Cooldown_Echo_Runa) <= 0.f)
	{
		Eskil.PressAbility(MilTags::Ability_Echo_Runa);
	}

	const float Distance = FVector::Dist2D(Target->GetActorLocation(), Eskil.GetActorLocation());
	if (Distance > 175.f)
	{
		// The camera looks at the locked target, so "forward" walks towards it.
		Eskil.InputMove(FVector2D(0.f, 1.f));
	}
	else
	{
		Eskil.InputMove(FVector2D::ZeroVector);
		if (Now >= NextAttackTime)
		{
			NextAttackTime = Now + 0.28;
			++AttackPresses;
			Eskil.PressAbility((AttackPresses % 7 == 0) ? MilTags::Ability_Attack_Heavy.GetTag() : MilTags::Ability_Attack_Light.GetTag());
		}
	}
}

void AMilSmokeTestDriver::BindNewCharacters()
{
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		AMilCharacterBase* Character = *It;
		if (!BoundCharacters.Contains(Character))
		{
			BoundCharacters.Add(Character);
			Character->OnHitReceived.AddUObject(this, &AMilSmokeTestDriver::HandleHit);
		}
	}
}

void AMilSmokeTestDriver::HandleHit(AMilCharacterBase* Victim, const FMilHitInfo& Hit, EMilHitResult Result)
{
	if (!Victim)
	{
		return;
	}

	UE_LOG(LogMillennium, Display, TEXT("MIL_SMOKE hit t=%.2f %s -> %s result=%s damage=%.0f victim_health=%.0f"),
		Elapsed, *GetNameSafe(Hit.Attacker), *Victim->GetName(), ResultName(Result), Hit.Damage, Victim->GetHealth());

	if (Victim->Team == EMilTeam::Player)
	{
		switch (Result)
		{
		case EMilHitResult::Evaded: ++HitsEvaded; break;
		case EMilHitResult::Blocked:
			++HitsBlocked;
			if (Victim->HasStateTag(MilTags::State_Shieldwall))
			{
				++ShieldBlocks;
			}
			break;
		case EMilHitResult::PerfectBlocked: ++PerfectBlocks; ++ShieldBlocks; break;
		case EMilHitResult::GuardBroken: ++GuardBreaks; DamageTaken += Hit.Damage * 0.5f; break;
		case EMilHitResult::Damaged:
		case EMilHitResult::Killed: ++HitsTaken; DamageTaken += Hit.Damage; break;
		}
	}
	else
	{
		switch (Result)
		{
		case EMilHitResult::Blocked:
		case EMilHitResult::PerfectBlocked: ++HitsBlockedByEnemies; break;
		case EMilHitResult::Killed: ++Kills; ++HitsDealt; DamageDealt += Hit.Damage; break;
		case EMilHitResult::Damaged: ++HitsDealt; DamageDealt += Hit.Damage; break;
		case EMilHitResult::GuardBroken: ++HitsDealt; DamageDealt += Hit.Damage * 0.5f; break;
		default: break;
		}
	}
}

void AMilSmokeTestDriver::TakeShot(const FString& Label)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Tools/_out/smoke") / FString::Printf(TEXT("shot_%s.png"), *Label));
	FScreenshotRequest::RequestScreenshot(Path, true, false);
	UE_LOG(LogMillennium, Display, TEXT("MIL_SMOKE screenshot t=%.2f %s"), Elapsed, *Path);
}

void AMilSmokeTestDriver::BeginFinish(float Delay)
{
	FinishAt = Elapsed + Delay;
}

void AMilSmokeTestDriver::WriteSummary(const AMilPlayerCharacter* Eskil)
{
	if (bSummaryWritten)
	{
		return;
	}
	bSummaryWritten = true;

	int32 Debt = 0;
	int32 HaleUses = 0;
	int32 RunaUses = 0;
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const UMilRunState* RunState = GameInstance->GetSubsystem<UMilRunState>())
		{
			Debt = RunState->GetDebt();
			HaleUses = RunState->GetEchoUses(TEXT("Hale"));
			RunaUses = RunState->GetEchoUses(TEXT("Runa"));

			FText QuestTitle;
			FText QuestObjective;
			const bool bHasQuest = RunState->GetTrackedQuest(QuestTitle, QuestObjective);
			UE_LOG(LogMillennium, Display,
				TEXT("MIL_SMOKE story x=%.0f quest=\"%s\" objective=\"%s\" hale_unlocked=%d runa_unlocked=%d met_maren=%d main_quest_done=%d"),
				Eskil ? Eskil->GetActorLocation().X : 0.f,
				bHasQuest ? *QuestTitle.ToString() : TEXT("none"), bHasQuest ? *QuestObjective.ToString() : TEXT("none"),
				RunState->IsEchoUnlocked(TEXT("Hale")) ? 1 : 0, RunState->IsEchoUnlocked(TEXT("Runa")) ? 1 : 0,
				RunState->HasFlag(TEXT("met_maren")) ? 1 : 0, RunState->IsQuestCompleted(TEXT("r1_main")) ? 1 : 0);
		}
	}

	const AMilGameMode* GameMode = GetWorld()->GetAuthGameMode<AMilGameMode>();

	UE_LOG(LogMillennium, Display,
		TEXT("MIL_SMOKE summary seconds=%.1f eskil_health=%.0f eskil_dead=%d wave=%d kills=%d hits_dealt=%d damage_dealt=%.0f blocked_by_enemies=%d hits_taken=%d damage_taken=%.0f blocked=%d shield_blocks=%d perfect_blocks=%d evaded=%d guard_breaks=%d attack_presses=%d debt=%d hale=%d runa=%d"),
		Elapsed, Eskil ? Eskil->GetHealth() : 0.f, Eskil && Eskil->IsDead() ? 1 : 0,
		GameMode ? GameMode->GetWaveNumber() : 0, Kills, HitsDealt, DamageDealt, HitsBlockedByEnemies,
		HitsTaken, DamageTaken, HitsBlocked, ShieldBlocks, PerfectBlocks, HitsEvaded, GuardBreaks,
		AttackPresses, Debt, HaleUses, RunaUses);
}
