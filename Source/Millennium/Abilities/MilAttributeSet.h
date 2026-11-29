#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "MilAttributeSet.generated.h"

#define MIL_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Combat values shared by Eskil and every enemy.
 *
 * Health, stamina and poise are the persistent values. The "Incoming" attributes
 * are meta attributes: effects write to them, and the set converts them into
 * changes of the persistent values and tells the owning character about it.
 */
UCLASS()
class MILLENNIUM_API UMilAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UMilAttributeSet();

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Health;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxHealth;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Stamina;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, Stamina)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxStamina;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, MaxStamina)

	/** Remaining poise. When it reaches zero the character staggers. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Poise;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, Poise)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxPoise;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, MaxPoise)

	/** Meta attribute: health damage of the hit being applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingDamage;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, IncomingDamage)

	/** Meta attribute: poise damage of the hit being applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingPoiseDamage;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, IncomingPoiseDamage)

	/** Meta attribute: healing being applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Meta")
	FGameplayAttributeData IncomingHealing;
	MIL_ATTRIBUTE_ACCESSORS(UMilAttributeSet, IncomingHealing)
};
