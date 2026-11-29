#include "Abilities/MilGameplayEffects.h"

#include "Abilities/MilAttributeSet.h"
#include "Core/MilGameplayTags.h"

namespace
{
	FGameplayModifierInfo MakeSetByCallerModifier(const FGameplayAttribute& Attribute, const FGameplayTag& DataTag)
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = DataTag;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		return Modifier;
	}

	FGameplayEffectModifierMagnitude MakeSetByCallerMagnitude(const FGameplayTag& DataTag)
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = DataTag;
		return FGameplayEffectModifierMagnitude(SetByCaller);
	}
}

UMilGE_Damage::UMilGE_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(MakeSetByCallerModifier(UMilAttributeSet::GetIncomingDamageAttribute(), MilTags::Data_Damage));
	Modifiers.Add(MakeSetByCallerModifier(UMilAttributeSet::GetIncomingPoiseDamageAttribute(), MilTags::Data_Poise));
}

UMilGE_Heal::UMilGE_Heal()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(MakeSetByCallerModifier(UMilAttributeSet::GetIncomingHealingAttribute(), MilTags::Data_Heal));
}

UMilGE_Cooldown::UMilGE_Cooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = MakeSetByCallerMagnitude(MilTags::Data_Duration);
}

UMilGE_Mend::UMilGE_Mend()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = MakeSetByCallerMagnitude(MilTags::Data_Duration);
	Period = FScalableFloat(MendPeriod);
	bExecutePeriodicEffectOnApplication = true;
	Modifiers.Add(MakeSetByCallerModifier(UMilAttributeSet::GetIncomingHealingAttribute(), MilTags::Data_Heal));
}
