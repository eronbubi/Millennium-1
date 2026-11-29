#pragma once

#include "CoreMinimal.h"
#include "Abilities/MilGameplayAbility.h"
#include "MilAbility_Defense.generated.h"

/**
 * Dodge: a quick dash in the movement direction. The character cannot be hit
 * during the first part of the dash. Can cancel an attack once the attack has
 * reached its recovery.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_Dodge : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Dodge();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Total length of the dodge in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float Duration = 0.5f;

	/** Seconds at the start of the dodge during which hits are evaded. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float InvulnerableDuration = 0.32f;

	/** Seconds of actual movement. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float DashDuration = 0.38f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float DashSpeed = 950.f;

private:
	void EndInvulnerability();
	void OnDodgeFinished();

	FTimerHandle InvulnerableTimer;
	FTimerHandle FinishTimer;
};

/**
 * Block: held guard. Frontal hits cost stamina instead of health. When stamina
 * runs out the guard breaks. Ends when the input is released.
 */
UCLASS()
class MILLENNIUM_API UMilAbility_Block : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Block();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void InputReleasedWhileActive() override;

	/** Walk speed while the guard is up. */
	UPROPERTY(EditDefaultsOnly, Category = "Block")
	float GuardWalkSpeed = 230.f;

private:
	float PreviousWalkSpeed = 0.f;
};
