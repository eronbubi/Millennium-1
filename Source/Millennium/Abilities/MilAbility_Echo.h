#pragma once

#include "CoreMinimal.h"
#include "Abilities/MilGameplayAbility.h"
#include "MilAbility_Echo.generated.h"

class AMilEchoActor;

/**
 * Base of the echoes of the fallen. Every use is counted in the debt counter.
 * Echoes cost no stamina and no mana; they are limited by cooldowns only.
 */
UCLASS(Abstract)
class MILLENNIUM_API UMilAbility_Echo : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Echo();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** Name of the comrade, used for the debt counter and for unlocking. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	FName EchoName;

protected:
	/** What this echo does. Called after the ability has committed. */
	virtual void PerformEcho(AMilCharacterBase* Character) {}

	/** Spawns the ghost at an offset from the character, given in the character's local space. */
	AMilEchoActor* SpawnEcho(AMilCharacterBase* Character, const FVector& LocalOffset, float LocalYaw, bool bWithShield, float Lifetime);
};

/**
 * Hale, the Shieldbearer. His ghost slams a shield into everything in front of
 * Eskil: enemies are thrown back and cannot act for a moment, and a raised
 * guard breaks. The shield then stays up briefly and blocks frontal hits; a
 * hit in the first moment is a perfect block and staggers the attacker.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_EchoHale : public UMilAbility_Echo
{
	GENERATED_BODY()

public:
	UMilAbility_EchoHale();

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Seconds the shield stays up after the bash. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float ShieldDuration = 1.2f;

	/** How far in front of Eskil the bash reaches, in centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float BashRange = 340.f;

	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float BashDamage = 10.f;

	/** Seconds an enemy hit by the bash cannot act. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float BashStagger = 1.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float BashPushSpeed = 700.f;

	/** Number of enemies the last bash hit. */
	int32 GetLastBashHits() const { return LastBashHits; }

protected:
	virtual void PerformEcho(AMilCharacterBase* Character) override;

private:
	int32 Bash(AMilCharacterBase* Character);
	void OnShieldExpired();

	FTimerHandle ShieldTimer;
	TWeakObjectPtr<AMilEchoActor> ShieldEcho;
	int32 LastBashHits = 0;
};

/**
 * Runa, the Field Medic. Her ghost tends to Eskil: part of the healing comes at
 * once, the rest over a few seconds. She cannot be called without a wound.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_EchoRuna : public UMilAbility_Echo
{
	GENERATED_BODY()

public:
	UMilAbility_EchoRuna();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	/** Health restored the moment she is called. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float InstantHeal = 25.f;

	/** Health restored over HealDuration after that. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float HealTotal = 35.f;

	/** Seconds the healing over time lasts. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float HealDuration = 4.f;

protected:
	virtual void PerformEcho(AMilCharacterBase* Character) override;
};
