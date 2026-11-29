#include "Abilities/MilAbility_Melee.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Characters/MilCharacterBase.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	FMilAttackStep MakeStep(const TCHAR* AnimationPath, float PlayRate, float Hit, float Recovery, float End, float Damage, float Poise, float Stamina)
	{
		FMilAttackStep Step;
		Step.Animation = FSoftObjectPath(AnimationPath);
		Step.PlayRate = PlayRate;
		Step.HitFraction = Hit;
		Step.RecoveryFraction = Recovery;
		Step.EndFraction = End;
		Step.Damage = Damage;
		Step.PoiseDamage = Poise;
		Step.StaminaCost = Stamina;
		return Step;
	}
}

UMilAbility_Melee::UMilAbility_Melee()
{
	ActivationBlockedTags.AddTag(MilTags::State_Attacking);
	ActivationBlockedTags.AddTag(MilTags::State_Dodging);
	CancelAbilitiesWithTag.AddTag(MilTags::Ability_Block);
}

void UMilAbility_Melee::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (Steps.IsEmpty() || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	StartStep(0);
}

void UMilAbility_Melee::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ClearTimers();
	SetCommitted(false);

	if (bWasCancelled)
	{
		if (AMilCharacterBase* Character = GetMilCharacter())
		{
			Character->StopAnimation(0.12f);
		}
	}

	CurrentStep = INDEX_NONE;
	bNextQueued = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMilAbility_Melee::InputPressedWhileActive()
{
	const AMilCharacterBase* Character = GetMilCharacter();
	const int32 NextStep = CurrentStep + 1;
	if (!Character || !Steps.IsValidIndex(NextStep))
	{
		return;
	}

	if (bCommitted)
	{
		bNextQueued = true;
	}
	else if (Steps[NextStep].StaminaCost <= 0.f || Character->GetStamina() > 0.f)
	{
		StartStep(NextStep);
	}
}

void UMilAbility_Melee::StartStep(int32 StepIndex)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !Steps.IsValidIndex(StepIndex))
	{
		Finish(true);
		return;
	}

	ClearTimers();
	CurrentStep = StepIndex;
	bNextQueued = false;

	const FMilAttackStep& Step = Steps[StepIndex];

	// The first swing is paid through the ability cost when the ability commits.
	if (StepIndex > 0)
	{
		Character->ConsumeStamina(Step.StaminaCost);
	}

	SetCommitted(true);
	Character->FaceAttackDirection();

	UAnimSequenceBase* Animation = Step.Animation.IsValid() ? MilAssets::Load<UAnimSequenceBase>(*Step.Animation.ToString()) : nullptr;
	const float Rate = FMath::Max(0.1f, Step.PlayRate);
	const float Length = (Animation ? Animation->GetPlayLength() : Step.FallbackLength) / Rate;

	Character->PlayAnimation(Animation, Rate, 0.08f, 0.2f);

	if (Step.LungeSpeed > 0.f)
	{
		Character->ApplyPush(Character->GetActorForwardVector() * Step.LungeSpeed, Step.LungeDuration);
	}

	FTimerManager& Timers = Character->GetWorldTimerManager();
	Timers.SetTimer(HitTimer, this, &UMilAbility_Melee::OnHitMoment, FMath::Max(0.01f, Length * Step.HitFraction), false);
	Timers.SetTimer(RecoveryTimer, this, &UMilAbility_Melee::OnRecovery, FMath::Max(0.02f, Length * Step.RecoveryFraction), false);
	Timers.SetTimer(EndTimer, this, &UMilAbility_Melee::OnStepEnd, FMath::Max(0.03f, Length * Step.EndFraction), false);
}

void UMilAbility_Melee::OnHitMoment()
{
	if (IsActive() && Steps.IsValidIndex(CurrentStep))
	{
		PerformHit(Steps[CurrentStep]);
	}
}

void UMilAbility_Melee::OnRecovery()
{
	if (!IsActive())
	{
		return;
	}

	SetCommitted(false);

	const AMilCharacterBase* Character = GetMilCharacter();
	const int32 NextStep = CurrentStep + 1;
	if (bNextQueued && Character && Steps.IsValidIndex(NextStep) && (Steps[NextStep].StaminaCost <= 0.f || Character->GetStamina() > 0.f))
	{
		StartStep(NextStep);
	}
}

void UMilAbility_Melee::OnStepEnd()
{
	Finish(false);
}

int32 UMilAbility_Melee::PerformHit(const FMilAttackStep& Step)
{
	AMilCharacterBase* Attacker = GetMilCharacter();
	UWorld* World = Attacker ? Attacker->GetWorld() : nullptr;
	if (!World)
	{
		return 0;
	}

	const float Radius = Step.Range * 0.6f;
	const FVector Center = Attacker->GetActorLocation() + Attacker->GetActorForwardVector() * (Step.Range - Radius);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MilMeleeHit), false, Attacker);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);

	TArray<AMilCharacterBase*> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AMilCharacterBase* Target = Cast<AMilCharacterBase>(Overlap.GetActor());
		if (Target && !Target->IsDead() && Attacker->IsHostileTo(Target) && Attacker->IsInFront(Target, 0.1f))
		{
			Targets.AddUnique(Target);
		}
	}

	// A perfect block staggers the attacker and cancels this ability, so the
	// targets are collected first and the step values are copied before any hit.
	const float Damage = Step.Damage;
	const float PoiseDamage = Step.PoiseDamage;
	const bool bBreaksGuard = Step.bBreaksGuard;
	for (AMilCharacterBase* Target : Targets)
	{
		FMilHitInfo Hit;
		Hit.Attacker = Attacker;
		Hit.Damage = Damage;
		Hit.PoiseDamage = PoiseDamage;
		Hit.bBreaksGuard = bBreaksGuard;
		Target->ReceiveHit(Hit);
	}

	return Targets.Num();
}

void UMilAbility_Melee::ClearTimers()
{
	if (const AMilCharacterBase* Character = GetMilCharacter())
	{
		FTimerManager& Timers = Character->GetWorldTimerManager();
		Timers.ClearTimer(HitTimer);
		Timers.ClearTimer(RecoveryTimer);
		Timers.ClearTimer(EndTimer);
	}
}

void UMilAbility_Melee::SetCommitted(bool bNewCommitted)
{
	bCommitted = bNewCommitted;
	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Attacking, bNewCommitted ? 1 : 0);
	}
}

UMilAbility_LightAttack::UMilAbility_LightAttack()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Light));

	// Hit fractions come from Tools/unreal/build_content.py, which measures when
	// the striking limb is fastest and when it is fully extended.
	Steps.Add(MakeStep(MilAssets::AnimAttack1, 1.2f, 0.44f, 0.60f, 0.85f, 18.f, 14.f, 11.f));
	Steps.Add(MakeStep(MilAssets::AnimAttack2, 1.2f, 0.44f, 0.60f, 0.85f, 18.f, 14.f, 11.f));
	Steps.Add(MakeStep(MilAssets::AnimAttack3, 1.2f, 0.27f, 0.45f, 0.75f, 24.f, 20.f, 14.f));
	StaminaCost = Steps[0].StaminaCost;
}

UMilAbility_HeavyAttack::UMilAbility_HeavyAttack()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Heavy));

	FMilAttackStep Step = MakeStep(MilAssets::AnimHeavyAttack, 1.25f, 0.63f, 0.78f, 0.92f, 40.f, 45.f, 26.f);
	Step.Range = 210.f;
	Step.LungeSpeed = 380.f;
	Step.LungeDuration = 0.22f;
	// Eskil's answer to a raised shield: the heavy swing breaks the guard.
	Step.bBreaksGuard = true;
	Steps.Add(Step);
	StaminaCost = Step.StaminaCost;
}

UMilAbility_ZealotAttack::UMilAbility_ZealotAttack()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Light));

	FMilAttackStep First = MakeStep(MilAssets::AnimAttack1, 1.f, 0.44f, 0.60f, 0.90f, 12.f, 8.f, 0.f);
	First.Range = 160.f;
	FMilAttackStep Second = MakeStep(MilAssets::AnimAttack2, 1.f, 0.44f, 0.60f, 0.95f, 12.f, 8.f, 0.f);
	Second.Range = 160.f;
	Steps.Add(First);
	Steps.Add(Second);
}

UMilAbility_OsricCombo::UMilAbility_OsricCombo()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Light));

	Steps.Add(MakeStep(MilAssets::AnimAttack1, 0.95f, 0.44f, 0.60f, 0.90f, 22.f, 20.f, 0.f));
	Steps.Add(MakeStep(MilAssets::AnimAttack2, 0.95f, 0.44f, 0.60f, 0.90f, 22.f, 20.f, 0.f));
	Steps.Add(MakeStep(MilAssets::AnimAttack3, 0.95f, 0.27f, 0.45f, 0.80f, 28.f, 26.f, 0.f));
	for (FMilAttackStep& Step : Steps)
	{
		Step.Range = 205.f;
	}
}

UMilAbility_OsricHeavy::UMilAbility_OsricHeavy()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Heavy));

	FMilAttackStep Step = MakeStep(MilAssets::AnimHeavyAttack, 0.9f, 0.63f, 0.78f, 0.97f, 45.f, 50.f, 0.f);
	Step.Range = 230.f;
	Step.LungeSpeed = 420.f;
	Step.LungeDuration = 0.25f;
	Steps.Add(Step);
}

UMilAbility_FootmanLight::UMilAbility_FootmanLight()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Light));

	Steps.Add(MakeStep(MilAssets::AnimAttack1, 0.85f, 0.44f, 0.60f, 0.90f, 20.f, 18.f, 0.f));
	Steps.Add(MakeStep(MilAssets::AnimAttack2, 0.85f, 0.44f, 0.60f, 0.95f, 22.f, 18.f, 0.f));
}

UMilAbility_FootmanHeavy::UMilAbility_FootmanHeavy()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Heavy));

	FMilAttackStep Step = MakeStep(MilAssets::AnimHeavyAttack, 0.8f, 0.63f, 0.78f, 0.97f, 38.f, 40.f, 0.f);
	Step.Range = 210.f;
	Step.LungeSpeed = 360.f;
	Step.LungeDuration = 0.25f;
	Steps.Add(Step);
}
