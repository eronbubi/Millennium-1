#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Characters/MilCharacterBase.h"
#include "MilCompanion.generated.h"

/**
 * Maren, the pilgrim who walks with Eskil. She follows him, keeps out of
 * fights and never attacks. Enemies ignore her, and she never stands in
 * Eskil's way: other characters walk through her.
 */
UCLASS()
class MILLENNIUM_API AMilCompanion : public AMilCharacterBase
{
	GENERATED_BODY()

public:
	AMilCompanion();

	/** The character she follows. Found automatically if not set. */
	TWeakObjectPtr<AMilCharacterBase> Leader;

	/** She starts walking when the leader is further away than this. */
	UPROPERTY(EditAnywhere, Category = "Companion")
	float FollowStartDistance = 420.f;

	/** She stops when she is this close to the leader. */
	UPROPERTY(EditAnywhere, Category = "Companion")
	float FollowStopDistance = 260.f;

	/** An enemy this close to the leader counts as a fight. */
	UPROPERTY(EditAnywhere, Category = "Companion")
	float ThreatRange = 1500.f;

	/** How far behind the leader she waits during a fight, away from the enemy. */
	UPROPERTY(EditAnywhere, Category = "Companion")
	float CombatDistance = 800.f;

	/** She is moved next to the leader when she falls further behind than this. */
	UPROPERTY(EditAnywhere, Category = "Companion")
	float CatchUpDistance = 3500.f;
};

/** Steers the companion. Like the enemy AI it walks straight lines; path finding comes with real levels. */
UCLASS()
class MILLENNIUM_API AMilCompanionController : public AAIController
{
	GENERATED_BODY()

public:
	AMilCompanionController();

	virtual void Tick(float DeltaSeconds) override;

	/** True while an enemy is close to the leader. */
	bool IsInCombat() const { return Threat.IsValid(); }

private:
	void RefreshLeaderAndThreat(AMilCompanion& Self);

	TWeakObjectPtr<AMilCharacterBase> Threat;
	double NextRefreshTime = 0.0;
	bool bMoving = false;
};
