#include "Abilities/MilAttributeSet.h"

#include "Characters/MilCharacterBase.h"
#include "GameplayEffectExtension.h"

UMilAttributeSet::UMilAttributeSet()
{
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitStamina(100.f);
	InitMaxStamina(100.f);
	InitPoise(30.f);
	InitMaxPoise(30.f);
	InitIncomingDamage(0.f);
	InitIncomingPoiseDamage(0.f);
	InitIncomingHealing(0.f);
}

void UMilAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
	}
	else if (Attribute == GetPoiseAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxPoise());
	}
}

void UMilAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
	}
	else if (Attribute == GetPoiseAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxPoise());
	}
}

void UMilAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	AMilCharacterBase* OwnerCharacter = Cast<AMilCharacterBase>(GetOwningActor());
	AActor* InstigatorActor = Data.EffectSpec.GetContext().GetOriginalInstigator();
	const FGameplayAttribute& Attribute = Data.EvaluatedData.Attribute;

	if (Attribute == GetIncomingDamageAttribute())
	{
		const float Damage = GetIncomingDamage();
		SetIncomingDamage(0.f);
		if (Damage > 0.f)
		{
			SetHealth(FMath::Clamp(GetHealth() - Damage, 0.f, GetMaxHealth()));
			if (OwnerCharacter)
			{
				OwnerCharacter->HandleHealthDamage(Damage, InstigatorActor);
			}
		}
	}
	else if (Attribute == GetIncomingPoiseDamageAttribute())
	{
		const float PoiseDamage = GetIncomingPoiseDamage();
		SetIncomingPoiseDamage(0.f);
		if (PoiseDamage > 0.f)
		{
			SetPoise(FMath::Clamp(GetPoise() - PoiseDamage, 0.f, GetMaxPoise()));
			if (OwnerCharacter)
			{
				OwnerCharacter->HandlePoiseDamage(PoiseDamage, InstigatorActor);
			}
		}
	}
	else if (Attribute == GetIncomingHealingAttribute())
	{
		const float Healing = GetIncomingHealing();
		SetIncomingHealing(0.f);
		if (Healing > 0.f)
		{
			SetHealth(FMath::Clamp(GetHealth() + Healing, 0.f, GetMaxHealth()));
		}
	}
	else if (Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
	else if (Attribute == GetStaminaAttribute())
	{
		SetStamina(FMath::Clamp(GetStamina(), 0.f, GetMaxStamina()));
	}
}
