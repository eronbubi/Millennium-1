#pragma once

#include "CoreMinimal.h"
#include "Abilities/MilGameplayAbility.h"
#include "MilAbility_Boss.generated.h"

class AMilCharacterBase;

/**
 * Ground slam: the attacker raises his weapon while a red ring spreads around
 * him, then strikes the ground. Everyone hostile inside the ring is hit, thrown
 * back and loses a raised guard. A dodge at the right moment evades it.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_Slam : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Slam();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Seconds between the warning and the strike. */
	float WindUp = 0.95f;
	float Recovery = 0.9f;
	float Radius = 400.f;
	float Damage = 32.f;
	float PushSpeed = 950.f;
	float StaggerDuration = 0.8f;

	/** Number of characters the last strike hit. */
	int32 GetLastHits() const { return LastHits; }

private:
	void Strike();

	FTimerHandle StrikeTimer;
	FTimerHandle EndTimer;
	int32 LastHits = 0;
};

/**
 * Charge: a short crouch, then the attacker runs straight ahead and bowls over
 * the first enemy in his way. A raised guard holds, at a high stamina cost.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_Charge : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Charge();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	float WindUp = 0.6f;
	float RunSpeed = 1500.f;
	float RunTime = 0.6f;
	float Recovery = 0.7f;
	float Damage = 28.f;

private:
	void StartRun();
	void CheckHit();
	void StopRun();

	FTimerHandle PhaseTimer;
	FTimerHandle HitTimer;
	bool bHasHit = false;
};
