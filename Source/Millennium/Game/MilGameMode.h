#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MilGameMode.generated.h"

class AMilCharacterBase;
class AMilEnemyCharacter;

/** Marks a place where the graybox game mode spawns an enemy. */
UCLASS()
class MILLENNIUM_API AMilEnemySpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AMilEnemySpawnPoint();

	/** Enemy type to spawn here. Footman if empty. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TSubclassOf<AMilEnemyCharacter> EnemyClass;
};

UCLASS()
class MILLENNIUM_API AMilPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};

/**
 * Game mode of the combat graybox: spawns waves of footmen, restarts the level
 * when Eskil dies and sends the next wave when the current one is defeated.
 */
UCLASS()
class MILLENNIUM_API AMilGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMilGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;

	/** Spawns one wave. Uses the spawn points of the level, or a line in front of Eskil if there are none. */
	void SpawnWave();

	int32 GetWaveNumber() const { return WaveNumber; }
	int32 GetAliveEnemyCount() const;
	int32 GetKillCount() const { return KillCount; }
	bool IsPlayerDead() const { return bPlayerDead; }

	/** Enemies per wave when the level has no spawn points. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	int32 EnemiesPerWave = 3;

	/** Seconds between the end of a wave and the next one. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	float NextWaveDelay = 4.f;

	/** Seconds between Eskil's death and the restart. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	float RestartDelay = 3.5f;

	/** Set to false to keep the game mode from spawning anything, e.g. in tests. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	bool bSpawnWaves = true;

	/** Gives Eskil every echo from the start. Story levels turn this off and unlock echoes through memories. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	bool bUnlockAllEchoes = true;

	/** Spawns Maren next to Eskil when the level begins. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	bool bSpawnCompanion = true;

	/** Quest started when the level begins. */
	UPROPERTY(EditAnywhere, Category = "Graybox")
	FName StartQuestId = TEXT("graybox_trial");

private:
	void HandleEnemyDeath(AMilCharacterBase* Enemy);
	void HandlePlayerDeath(AMilCharacterBase* Player);
	void RestartAfterDeath();
	AMilEnemyCharacter* SpawnEnemy(TSubclassOf<AMilEnemyCharacter> EnemyClass, const FVector& Location, const FRotator& Rotation);

	UPROPERTY()
	TArray<TObjectPtr<AMilEnemyCharacter>> Enemies;

	FTimerHandle NextWaveTimer;
	FTimerHandle RestartTimer;
	int32 WaveNumber = 0;
	int32 KillCount = 0;
	bool bPlayerDead = false;
};
