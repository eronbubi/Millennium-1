#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MilGameMode.generated.h"

class AMilCharacterBase;
class AMilCompanion;
class AMilEnemyCharacter;

/**
 * Marks a place where an enemy appears.
 *
 * Without an encounter name the point belongs to the waves of the graybox.
 * With a name the enemy waits until a story trigger starts that encounter.
 */
UCLASS()
class MILLENNIUM_API AMilEnemySpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AMilEnemySpawnPoint();

	/** Enemy type to spawn here. Footman if empty. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<AMilEnemyCharacter> EnemyClass;

	/** Encounter this point belongs to, e.g. "guards". Empty for wave spawns. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	FName EncounterName;
};

UCLASS()
class MILLENNIUM_API AMilPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};

/**
 * Game mode of the game. With its default values it runs the combat graybox:
 * waves of enemies, every echo available, Maren at Eskil's side. Story levels
 * use AMilStoryGameMode, which turns all of that off.
 */
UCLASS()
class MILLENNIUM_API AMilGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMilGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;

	/** Spawns one wave. Uses the wave spawn points of the level, or a line in front of Eskil if there are none. */
	void SpawnWave();

	/** Spawns the enemies of every spawn point with this encounter name. Returns how many appeared. */
	int32 SpawnEncounter(FName EncounterName);

	/** Brings Maren to Eskil's side. Does nothing if she is already there. */
	AMilCompanion* SpawnCompanion();

	int32 GetWaveNumber() const { return WaveNumber; }
	int32 GetAliveEnemyCount() const;
	int32 GetKillCount() const { return KillCount; }
	bool IsPlayerDead() const { return bPlayerDead; }

	/** Enemies per wave when the level has no spawn points. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	int32 EnemiesPerWave = 3;

	/** Seconds between the end of a wave and the next one. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	float NextWaveDelay = 4.f;

	/** Seconds between Eskil's death and the restart. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	float RestartDelay = 3.5f;

	/** Sends waves of enemies. Off in story levels and in tests. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	bool bSpawnWaves = true;

	/** Gives Eskil every echo from the start. Story levels unlock echoes through memories. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	bool bUnlockAllEchoes = true;

	/** Spawns Maren next to Eskil when the level begins. Story levels bring her in through a trigger. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	bool bSpawnCompanion = true;

	/** Eskil returns to the last checkpoint after dying, with the story state saved there. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	bool bUseCheckpoints = false;

	/** Quest started when the level begins. */
	UPROPERTY(EditAnywhere, Category = "Rules")
	FName StartQuestId = TEXT("graybox_trial");

private:
	void HandleEnemyDeath(AMilCharacterBase* Enemy);
	void HandlePlayerDeath(AMilCharacterBase* Player);
	void RestartAfterDeath();
	AMilEnemyCharacter* SpawnEnemy(TSubclassOf<AMilEnemyCharacter> EnemyClass, const FVector& Location, const FRotator& Rotation);

	UPROPERTY()
	TArray<TObjectPtr<AMilEnemyCharacter>> Enemies;

	UPROPERTY()
	TObjectPtr<AMilCompanion> Companion;

	FTimerHandle NextWaveTimer;
	FTimerHandle RestartTimer;
	int32 WaveNumber = 0;
	int32 KillCount = 0;
	bool bPlayerDead = false;
};

/** Game mode of the story levels: no waves, echoes come from memories, checkpoints are on. */
UCLASS()
class MILLENNIUM_API AMilStoryGameMode : public AMilGameMode
{
	GENERATED_BODY()

public:
	AMilStoryGameMode();
};
