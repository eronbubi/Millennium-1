#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "MilEnemyAIController.generated.h"

class AMilCharacterBase;
class AMilEnemyCharacter;
class UMilCombatDirector;

/** What an enemy is doing right now. */
UENUM()
enum class EMilAIState : uint8
{
	/** No target. */
	Idle,
	/** Walking towards the target until the hold distance is reached. */
	Approach,
	/** Circling at a distance, waiting for an attack token. */
	Hold,
	/** Has a token and walks into attack range. */
	Close,
	/** An attack ability is running. */
	Attack,
	/** Pause after an attack or a stagger. */
	Recover,
	/** Guard raised in reaction to an incoming attack. */
	Guard
};

/**
 * Melee AI of the Order's warriors, written as a small state machine in code.
 *
 * It steers the pawn directly instead of using path finding, which is enough
 * for open arenas. Path finding has to be added before levels get obstacles.
 */
UCLASS()
class MILLENNIUM_API AMilEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMilEnemyAIController();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnUnPossess() override;

	EMilAIState GetState() const { return State; }

private:
	void SetState(EMilAIState NewState);
	AMilCharacterBase* FindTarget(const AMilEnemyCharacter& Self);
	void StartAttack(AMilEnemyCharacter& Self, const FGameplayTag& Attack);
	bool TryBlockReaction(AMilEnemyCharacter& Self, const AMilCharacterBase& Target, float Distance);
	void ReleaseToken(AMilEnemyCharacter& Self);
	UMilCombatDirector* GetDirector() const;

	EMilAIState State = EMilAIState::Idle;
	float StateTime = 0.f;
	float StateDuration = 0.f;

	float StrafeSign = 1.f;
	double NextStrafeFlipTime = 0.0;
	double NextTokenRequestTime = 0.0;
	double NextTargetSearchTime = 0.0;

	FGameplayTag CurrentAttackTag;
	int32 LastSeenAttackStep = 0;
	bool bReactedToAttack = false;

	/** World time at which this enemy first had a target. Negative until then. */
	double FirstTargetTime = -1.0;

	TWeakObjectPtr<AMilCharacterBase> CachedTarget;
};
