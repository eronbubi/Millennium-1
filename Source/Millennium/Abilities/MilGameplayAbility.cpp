#include "Abilities/MilGameplayAbility.h"

#include "Abilities/MilGameplayEffects.h"
#include "AbilitySystemComponent.h"
#include "Characters/MilCharacterBase.h"
#include "Core/MilGameplayTags.h"

UMilGameplayAbility::UMilGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	ActivationBlockedTags.AddTag(MilTags::State_Dead);
	ActivationBlockedTags.AddTag(MilTags::State_Staggered);
}

AMilCharacterBase* UMilGameplayAbility::GetMilCharacter() const
{
	return Cast<AMilCharacterBase>(GetAvatarActorFromActorInfo());
}

void UMilGameplayAbility::Finish(bool bWasCancelled)
{
	if (IsActive())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bWasCancelled);
	}
}

bool UMilGameplayAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags))
	{
		return false;
	}
	if (StaminaCost <= 0.f)
	{
		return true;
	}
	const AMilCharacterBase* Character = ActorInfo ? Cast<AMilCharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Character && Character->GetStamina() > 0.f;
}

void UMilGameplayAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);

	if (StaminaCost > 0.f)
	{
		if (AMilCharacterBase* Character = ActorInfo ? Cast<AMilCharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr)
		{
			Character->ConsumeStamina(StaminaCost);
		}
	}
}

void UMilGameplayAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (CooldownDuration <= 0.f || CooldownTags.IsEmpty())
	{
		return;
	}

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(UMilGE_Cooldown::StaticClass(), 1.f);
	if (Spec.IsValid())
	{
		Spec.Data->DynamicGrantedTags.AppendTags(CooldownTags);
		Spec.Data->SetSetByCallerMagnitude(MilTags::Data_Duration, CooldownDuration);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
	}
}

const FGameplayTagContainer* UMilGameplayAbility::GetCooldownTags() const
{
	return CooldownTags.IsEmpty() ? nullptr : &CooldownTags;
}
