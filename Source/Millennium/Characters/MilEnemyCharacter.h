#pragma once

#include "CoreMinimal.h"
#include "Characters/MilCharacterBase.h"
#include "MilEnemyCharacter.generated.h"

/**
 * Base of the warriors of the Unfallen Order. Holds the values the AI
 * controller needs to fight; subclasses set them per enemy type.
 */
UCLASS(Abstract)
class MILLENNIUM_API AMilEnemyCharacter : public AMilCharacterBase
{
	GENERATED_BODY()

public:
	AMilEnemyCharacter();

	virtual void FaceAttackDirection() override;

	/** The character this enemy is fighting. Set by its AI controller. */
	TWeakObjectPtr<AMilCharacterBase> CombatTarget;

	/** Distance at which the enemy notices Eskil. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float AggroRange = 2400.f;

	/** Distance from which a swing can connect. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float AttackRange = 165.f;

	/** Distance the enemy keeps while it waits for its turn. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float HoldDistance = 430.f;

	/** Chance to pick the heavy attack instead of the light one. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float HeavyAttackChance = 0.3f;

	/** Chance to follow a light swing with the next one. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float ComboChance = 0.4f;

	/** Chance to raise the guard when Eskil starts an attack nearby. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float BlockChance = 0.45f;

	/** Seconds the guard stays up after a block reaction. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float BlockHoldTime = 0.9f;

	/** Pause after an attack, picked between Min and Max. */
	UPROPERTY(EditAnywhere, Category = "AI")
	float RecoverTimeMin = 1.1f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float RecoverTimeMax = 2.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	bool bCanBlock = false;

	/** Quest event reported when this enemy dies, e.g. "kill_footman". */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName DeathEvent;

	/** Bosses get a large health bar with their name on the HUD. */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bIsBoss = false;

	/** Story flag set when this enemy dies, e.g. to open a gate. */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName DeathFlag;

	/**
	 * Picks the attack to start at this distance from the target.
	 * Returns false if the target is out of reach of every attack.
	 */
	virtual bool ChooseAttack(float Distance, FGameplayTag& OutAttack) const;

	/** Fight phase of a boss, starting at 1. */
	int32 GetPhase() const { return Phase; }

protected:
	virtual void Die(AActor* Killer) override;

	int32 Phase = 1;
};

/**
 * Pilgrim Zealot: an unarmed believer. Weak and easy to stagger, but quick,
 * and he comes in groups. Never blocks.
 */
UCLASS()
class MILLENNIUM_API AMilZealot : public AMilEnemyCharacter
{
	GENERATED_BODY()

public:
	AMilZealot();

protected:
	virtual void GrantStartupAbilities() override;
};

/**
 * Warden Osric, keeper of the shrine and boss of the first region. A footman
 * grown old in the job: far tougher, chains three swings, blocks often and
 * gives Eskil little room to breathe.
 */
UCLASS()
class MILLENNIUM_API AMilWardenOsric : public AMilEnemyCharacter
{
	GENERATED_BODY()

public:
	AMilWardenOsric();

	virtual bool ChooseAttack(float Distance, FGameplayTag& OutAttack) const override;

	/** Health shares below which the next phase starts. */
	static constexpr float PhaseTwoAt = 0.6f;
	static constexpr float PhaseThreeAt = 0.3f;

protected:
	virtual void GrantStartupAbilities() override;
	virtual void OnHitTaken(const FMilHitInfo& Hit, EMilHitResult Result) override;

private:
	/** He roars, shakes off the fight for a moment and fights harder from now on. */
	void EnterPhase(int32 NewPhase);
	void EndRoar();

	FTimerHandle RoarTimer;
};

/** Footman: sword and shield, blocks, attacks with two swings or an overhead blow. */
UCLASS()
class MILLENNIUM_API AMilFootman : public AMilEnemyCharacter
{
	GENERATED_BODY()

public:
	AMilFootman();

protected:
	virtual void GrantStartupAbilities() override;
};
