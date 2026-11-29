#include "Game/MilGameMode.h"

#include "Characters/MilCompanion.h"
#include "Characters/MilEnemyCharacter.h"
#include "Characters/MilPlayerCharacter.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MilHUD.h"
#include "Game/MilRunState.h"
#include "Kismet/GameplayStatics.h"
#include "Millennium.h"
#include "TimerManager.h"

// --- Spawn point -------------------------------------------------------------

AMilEnemySpawnPoint::AMilEnemySpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

// --- Player controller -------------------------------------------------------

void AMilPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

// --- Game mode ---------------------------------------------------------------

AMilGameMode::AMilGameMode()
{
	DefaultPawnClass = AMilPlayerCharacter::StaticClass();
	PlayerControllerClass = AMilPlayerController::StaticClass();
	HUDClass = AMilHUD::StaticClass();
}

AMilStoryGameMode::AMilStoryGameMode()
{
	bSpawnWaves = false;
	bUnlockAllEchoes = false;
	bSpawnCompanion = false;
	bUseCheckpoints = true;
	StartQuestId = NAME_None;
}

void AMilGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// Before Eskil is spawned, so his echoes are available from the first frame.
	UMilRunState* RunState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr;
	if (RunState && bUnlockAllEchoes)
	{
		RunState->UnlockEcho(TEXT("Hale"));
		RunState->UnlockEcho(TEXT("Runa"));
	}
}

void AMilGameMode::StartPlay()
{
	Super::StartPlay();

	// The engine's own status lines ("Preparing Textures ...") do not belong on the player's screen.
	GAreScreenMessagesEnabled = false;

	UMilRunState* RunState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr;
	AMilCharacterBase* Player = Cast<AMilCharacterBase>(UGameplayStatics::GetPlayerPawn(this, 0));

	if (RunState && !StartQuestId.IsNone() && !RunState->GetQuestProgress(StartQuestId))
	{
		RunState->StartQuest(StartQuestId);
	}

	if (Player)
	{
		Player->OnDeath.AddUObject(this, &AMilGameMode::HandlePlayerDeath);

		if (RunState && bUseCheckpoints)
		{
			const FString CurrentLevel = UGameplayStatics::GetCurrentLevelName(this, true);
			FString CheckpointLevel;
			FTransform CheckpointPlace;
			if (RunState->GetCheckpoint(CheckpointLevel, CheckpointPlace) && CheckpointLevel == CurrentLevel)
			{
				// Returning after a death: stand where the checkpoint was set.
				Player->SetActorLocationAndRotation(CheckpointPlace.GetLocation(), CheckpointPlace.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
				if (AController* PlayerController = Player->GetController())
				{
					PlayerController->SetControlRotation(FRotator(0.f, CheckpointPlace.Rotator().Yaw, 0.f));
				}
			}
			else
			{
				// A new level: its start is the first checkpoint.
				RunState->SetCheckpoint(CurrentLevel, Player->GetActorTransform());
				RunState->SaveToSlot();
			}

			// Once Maren has joined, she is there whenever a level starts.
			if (RunState->HasFlag(TEXT("met_maren")))
			{
				SpawnCompanion();
			}
		}

		if (bSpawnCompanion)
		{
			SpawnCompanion();
		}
	}

	if (bSpawnWaves)
	{
		SpawnWave();
	}
}

int32 AMilGameMode::GetAliveEnemyCount() const
{
	int32 Count = 0;
	for (const AMilEnemyCharacter* Enemy : Enemies)
	{
		if (IsValid(Enemy) && !Enemy->IsDead())
		{
			++Count;
		}
	}
	return Count;
}

AMilCompanion* AMilGameMode::SpawnCompanion()
{
	if (IsValid(Companion))
	{
		return Companion;
	}

	AMilCharacterBase* Player = Cast<AMilCharacterBase>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player)
	{
		return nullptr;
	}

	const FRotator Facing(0.f, Player->GetActorRotation().Yaw, 0.f);
	const FVector Place = Player->GetActorLocation() - Facing.Vector() * 260.f - FRotationMatrix(Facing).GetUnitAxis(EAxis::Y) * 140.f;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Companion = GetWorld()->SpawnActor<AMilCompanion>(Place, Facing, Params);
	if (Companion)
	{
		Companion->Leader = Player;
	}
	return Companion;
}

AMilEnemyCharacter* AMilGameMode::SpawnEnemy(TSubclassOf<AMilEnemyCharacter> EnemyClass, const FVector& Location, const FRotator& Rotation)
{
	UClass* ClassToSpawn = EnemyClass ? EnemyClass.Get() : AMilFootman::StaticClass();

	// Put the enemy on the ground below the requested point.
	FVector SpawnLocation = Location;
	FHitResult Ground;
	const FVector TraceStart = Location + FVector(0.f, 0.f, 300.f);
	const FVector TraceEnd = Location - FVector(0.f, 0.f, 2000.f);
	if (GetWorld()->LineTraceSingleByChannel(Ground, TraceStart, TraceEnd, ECC_WorldStatic))
	{
		SpawnLocation = Ground.ImpactPoint + FVector(0.f, 0.f, 98.f);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AMilEnemyCharacter* Enemy = GetWorld()->SpawnActor<AMilEnemyCharacter>(ClassToSpawn, SpawnLocation, Rotation, Params);
	if (Enemy)
	{
		Enemy->OnDeath.AddUObject(this, &AMilGameMode::HandleEnemyDeath);
		Enemies.Add(Enemy);
	}
	return Enemy;
}

int32 AMilGameMode::SpawnEncounter(FName EncounterName)
{
	if (EncounterName.IsNone())
	{
		return 0;
	}

	int32 Spawned = 0;
	for (TActorIterator<AMilEnemySpawnPoint> It(GetWorld()); It; ++It)
	{
		if (It->EncounterName == EncounterName && SpawnEnemy(It->EnemyClass, It->GetActorLocation(), It->GetActorRotation()))
		{
			++Spawned;
		}
	}

	UE_LOG(LogMillennium, Log, TEXT("Encounter %s: %d enemies spawned."), *EncounterName.ToString(), Spawned);
	return Spawned;
}

void AMilGameMode::SpawnWave()
{
	Enemies.RemoveAll([](const TObjectPtr<AMilEnemyCharacter>& Enemy) { return !IsValid(Enemy); });
	++WaveNumber;

	int32 Spawned = 0;
	bool bHasWavePoints = false;
	for (TActorIterator<AMilEnemySpawnPoint> It(GetWorld()); It; ++It)
	{
		if (!It->EncounterName.IsNone())
		{
			continue;
		}
		bHasWavePoints = true;
		if (SpawnEnemy(It->EnemyClass, It->GetActorLocation(), It->GetActorRotation()))
		{
			++Spawned;
		}
	}

	if (!bHasWavePoints)
	{
		// No spawn points: line the enemies up in front of Eskil.
		const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		const FVector Origin = Player ? Player->GetActorLocation() : FVector::ZeroVector;
		const FRotator Facing = Player ? FRotator(0.f, Player->GetActorRotation().Yaw, 0.f) : FRotator::ZeroRotator;
		const FVector Forward = Facing.Vector();
		const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);

		for (int32 Index = 0; Index < EnemiesPerWave; ++Index)
		{
			const float Side = (Index - (EnemiesPerWave - 1) * 0.5f) * 320.f;
			const FVector Location = Origin + Forward * 1100.f + Right * Side;
			if (SpawnEnemy(nullptr, Location, (Origin - Location).Rotation()))
			{
				++Spawned;
			}
		}
	}

	UE_LOG(LogMillennium, Log, TEXT("Wave %d: %d enemies spawned."), WaveNumber, Spawned);
}

void AMilGameMode::HandleEnemyDeath(AMilCharacterBase* Enemy)
{
	++KillCount;

	if (bSpawnWaves && !bPlayerDead && GetAliveEnemyCount() == 0)
	{
		GetWorldTimerManager().SetTimer(NextWaveTimer, this, &AMilGameMode::SpawnWave, NextWaveDelay, false);
	}
}

void AMilGameMode::HandlePlayerDeath(AMilCharacterBase* Player)
{
	bPlayerDead = true;
	GetWorldTimerManager().ClearTimer(NextWaveTimer);
	GetWorldTimerManager().SetTimer(RestartTimer, this, &AMilGameMode::RestartAfterDeath, RestartDelay, false);
}

void AMilGameMode::RestartAfterDeath()
{
	if (bUseCheckpoints)
	{
		if (UMilRunState* RunState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr)
		{
			RunState->RestoreCheckpointSave();
		}
	}

	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)), false);
}
