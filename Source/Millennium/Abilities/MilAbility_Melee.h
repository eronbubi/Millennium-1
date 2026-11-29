#pragma once

#include "CoreMinimal.h"
#include "Abilities/MilGameplayAbility.h"
#include "MilAbility_Melee.generated.h"

class UAnimSequenceBase;

/** One swing of a melee attack. Times are fractions of the animation length. */
USTRUCT()
struct FMilAttackStep
{
	GENERATED_BODY()

	/** Animation of the swing. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	FSoftObjectPath Animation;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float PlayRate = 1.f;

	/** Length used when the animation asset is missing, in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float FallbackLength = 1.f;

	/** Moment of impact. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float HitFraction = 0.35f;

	/** From here on the next swing can start and a dodge can cancel the attack. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float RecoveryFraction = 0.55f;

	/** The attack ends here if no further swing follows. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float EndFraction = 0.85f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float Damage = 18.f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float PoiseDamage = 15.f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float StaminaCost = 12.f;

	/** The swing goes through a raised guard and breaks it. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	bool bBreaksGuard = false;

	/** How far in front of the attacker the swing reaches, in centimetres. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float Range = 190.f;

	/** Forward speed of the short step into the swing. */
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float LungeSpeed = 320.f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float LungeDuration = 0.18f;
};

/**
 * Melee attack made of one or more swings. Pressing the input again during a
 * swing queues the next one; it starts when the current swing reaches its
 * recovery. Used by Eskil and by enemies with different step values.
 */
UCLASS(Abstract)
class MILLENNIUM_API UMilAbility_Melee : public UMilGameplayAbility
{
	GENERATED_BODY()

public:
	UMilAbility_Melee();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void InputPressedWhileActive() override;

	/** Index of the swing that is running, or -1. */
	int32 GetCurrentStep() const { return CurrentStep; }

	/** True between the start of a swing and its recovery. */
	bool IsInCommittedPhase() const { return bCommitted; }

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TArray<FMilAttackStep> Steps;

protected:
	void StartStep(int32 StepIndex);
	void OnHitMoment();
	void OnRecovery();
	void OnStepEnd();

	/** Applies the swing to everything hostile in front of the attacker. */
	int32 PerformHit(const FMilAttackStep& Step);

private:
	void ClearTimers();
	void SetCommitted(bool bNewCommitted);

	int32 CurrentStep = INDEX_NONE;
	bool bNextQueued = false;
	bool bCommitted = false;

	FTimerHandle HitTimer;
	FTimerHandle RecoveryTimer;
	FTimerHandle EndTimer;
};

/** Eskil's light combo: three quick swings. */
UCLASS()
class MILLENNIUM_API UMilAbility_LightAttack : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_LightAttack();
};

/** Eskil's heavy attack: one slow swing that breaks poise. */
UCLASS()
class MILLENNIUM_API UMilAbility_HeavyAttack : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_HeavyAttack();
};

/** Pilgrim Zealot: one or two quick, weak blows with bare hands. */
UCLASS()
class MILLENNIUM_API UMilAbility_ZealotAttack : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_ZealotAttack();
};

/** Warden Osric: up to three heavy-handed swings in a row. */
UCLASS()
class MILLENNIUM_API UMilAbility_OsricCombo : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_OsricCombo();
};

/** Warden Osric: a slow blow with long reach that breaks a guard. */
UCLASS()
class MILLENNIUM_API UMilAbility_OsricHeavy : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_OsricHeavy();
};

/** Footman: two telegraphed swings. */
UCLASS()
class MILLENNIUM_API UMilAbility_FootmanLight : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_FootmanLight();
};

/** Footman: slow overhead blow. */
UCLASS()
class MILLENNIUM_API UMilAbility_FootmanHeavy : public UMilAbility_Melee
{
	GENERATED_BODY()

public:
	UMilAbility_FootmanHeavy();
};
