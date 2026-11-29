#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "MilGameplayAbility.generated.h"

class AMilCharacterBase;

/**
 * Base of every ability in the game.
 *
 * Adds what the stock ability lacks for this game: a stamina cost that only
 * needs stamina above zero (so the last action always comes out), cooldowns
 * that are configured in code without effect assets, and input callbacks for
 * abilities that react to a second press or to a release.
 */
UCLASS(Abstract)
class MILLENNIUM_API UMilGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMilGameplayAbility();

	/** The input of this ability was pressed again while it is running. */
	virtual void InputPressedWhileActive() {}

	/** The input of this ability was released while it is running. */
	virtual void InputReleasedWhileActive() {}

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual const FGameplayTagContainer* GetCooldownTags() const override;

	/** Stamina removed when the ability is committed. The ability only needs stamina above zero. */
	UPROPERTY(EditDefaultsOnly, Category = "Cost")
	float StaminaCost = 0.f;

	/** Cooldown in seconds. Zero means no cooldown. */
	UPROPERTY(EditDefaultsOnly, Category = "Cooldown")
	float CooldownDuration = 0.f;

	/** Tags that mark this ability as cooling down. */
	UPROPERTY(EditDefaultsOnly, Category = "Cooldown")
	FGameplayTagContainer CooldownTags;

protected:
	AMilCharacterBase* GetMilCharacter() const;

	/** Ends the ability from inside. */
	void Finish(bool bWasCancelled = false);
};
