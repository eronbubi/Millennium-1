#pragma once

#include "CoreMinimal.h"
#include "Characters/MilCharacterBase.h"
#include "GameFramework/Actor.h"
#include "MilSmokeTest.generated.h"

class AMilPlayerCharacter;

/**
 * Automated playtest. A simple bot plays Eskil through the same input entry
 * points as a real player, the driver counts what happens, takes screenshots
 * and quits the game.
 *
 * Started with the console command "Mil.SmokeTest [seconds]", usually through
 * Tools/RunSmokeTest.ps1. It proves that the game runs and that the systems
 * work together; it does not judge how the fight feels.
 */
UCLASS()
class MILLENNIUM_API AMilSmokeTestDriver : public AActor
{
	GENERATED_BODY()

public:
	AMilSmokeTestDriver();

	virtual void Tick(float DeltaSeconds) override;

	/** Seconds the bot fights before the test ends. */
	float Duration = 25.f;

private:
	void DriveBot(AMilPlayerCharacter& Eskil);
	void LoadRoute();

	TArray<FVector> Route;
	int32 RouteIndex = 0;
	bool bRouteLoaded = false;
	void BindNewCharacters();
	void HandleHit(AMilCharacterBase* Victim, const FMilHitInfo& Hit, EMilHitResult Result);
	void TakeShot(const FString& Label);
	void BeginFinish(float Delay);
	void WriteSummary(const AMilPlayerCharacter* Eskil);

	TSet<TWeakObjectPtr<AMilCharacterBase>> BoundCharacters;

	float Elapsed = 0.f;
	float FinishAt = -1.f;
	int32 NextShotIndex = 0;
	bool bDeathSeen = false;
	bool bSummaryWritten = false;

	double NextAttackTime = 0.0;
	double NextDefenseTime = 0.0;
	double BlockReleaseTime = 0.0;
	int32 AttackPresses = 0;
	int32 DefenseIndex = 0;

	// What happened to Eskil.
	int32 HitsTaken = 0;
	int32 HitsBlocked = 0;
	int32 HitsEvaded = 0;
	int32 ShieldBlocks = 0;
	int32 PerfectBlocks = 0;
	int32 GuardBreaks = 0;

	// What Eskil did to the enemies.
	int32 HitsDealt = 0;
	int32 HitsBlockedByEnemies = 0;
	int32 Kills = 0;
	float DamageDealt = 0.f;
	float DamageTaken = 0.f;
};
