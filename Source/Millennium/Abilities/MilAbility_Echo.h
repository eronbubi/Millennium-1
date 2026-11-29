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
 * Hale, the Shieldbearer. His ghost raises a shield in front of Eskil that
 * blocks frontal hits for a short time. A hit in the first moment after the
 * shield appears is a perfect block and staggers the attacker.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_EchoHale : public UMilAbility_Echo
{
	GENERATED_BODY()

public:
	UMilAbility_EchoHale();

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Seconds the shield stays up. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float ShieldDuration = 1.f;

protected:
	virtual void PerformEcho(AMilCharacterBase* Character) override;

private:
	void OnShieldExpired();

	FTimerHandle ShieldTimer;
	TWeakObjectPtr<AMilEchoActor> ShieldEcho;
};

/**
 * Runa, the Field Medic. Her ghost tends to Eskil and heals him over time.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_EchoRuna : public UMilAbility_Echo
{
	GENERATED_BODY()

public:
	UMilAbility_EchoRuna();

	/** Health restored over the whole duration. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float HealTotal = 45.f;

	/** Seconds the healing lasts. */
	UPROPERTY(EditDefaultsOnly, Category = "Echo")
	float HealDuration = 6.f;

protected:
	virtual void PerformEcho(AMilCharacterBase* Character) override;
};
