#include "Game/MilGameMode.h"

#include "Characters/MilCompanion.h"
#include "Characters/MilEnemyCharacter.h"
#include "Characters/MilPlayerCharacter.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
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

	if (UMilRunState* RunState = GetGameInstance() ? GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr)
	{
		if (!StartQuestId.IsNone() && !RunState->GetQuestProgress(StartQuestId))
		{
			RunState->StartQuest(StartQuestId);
		}
	}

	if (AMilCharacterBase* Player = Cast<AMilCharacterBase>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Player->OnDeath.AddUObject(this, &AMilGameMode::HandlePlayerDeath);

		if (bSpawnCompanion)
		{
			const FRotator Facing(0.f, Player->GetActorRotation().Yaw, 0.f);
			const FVector Place = Player->GetActorLocation() - Facing.Vector() * 260.f - FRotationMatrix(Facing).GetUnitAxis(EAxis::Y) * 140.f;

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (AMilCompanion* Maren = GetWorld()->SpawnActor<AMilCompanion>(Place, Facing, Params))
			{
				Maren->Leader = Player;
			}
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

void AMilGameMode::SpawnWave()
{
	Enemies.RemoveAll([](const TObjectPtr<AMilEnemyCharacter>& Enemy) { return !IsValid(Enemy); });
	++WaveNumber;

	int32 Spawned = 0;
	for (TActorIterator<AMilEnemySpawnPoint> It(GetWorld()); It; ++It)
	{
		if (SpawnEnemy(It->EnemyClass, It->GetActorLocation(), It->GetActorRotation()))
		{
			++Spawned;
		}
	}

	if (Spawned == 0)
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
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)), false);
}
