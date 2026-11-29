#include "Abilities/MilAbility_Defense.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Characters/MilCharacterBase.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

// --- Dodge -------------------------------------------------------------------

UMilAbility_Dodge::UMilAbility_Dodge()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Dodge));

	StaminaCost = 22.f;

	ActivationOwnedTags.AddTag(MilTags::State_Dodging);
	ActivationBlockedTags.AddTag(MilTags::State_Dodging);
	ActivationBlockedTags.AddTag(MilTags::State_Attacking);
	CancelAbilitiesWithTag.AddTag(MilTags::Ability_Attack);
	CancelAbilitiesWithTag.AddTag(MilTags::Ability_Block);
}

void UMilAbility_Dodge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector Direction = Character->GetDodgeDirection().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = -Character->GetActorForwardVector();
	}

	Character->ApplyPush(Direction * DashSpeed, DashDuration);

	if (UAnimSequenceBase* Animation = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimDodge))
	{
		const float Rate = FMath::Clamp(Animation->GetPlayLength() / FMath::Max(0.1f, Duration), 0.5f, 3.f);
		Character->PlayAnimation(Animation, Rate, 0.05f, 0.15f);
	}

	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Invulnerable, 1);
	}

	FTimerManager& Timers = Character->GetWorldTimerManager();
	Timers.SetTimer(InvulnerableTimer, this, &UMilAbility_Dodge::EndInvulnerability, InvulnerableDuration, false);
	Timers.SetTimer(FinishTimer, this, &UMilAbility_Dodge::OnDodgeFinished, Duration, false);
}

void UMilAbility_Dodge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (const AMilCharacterBase* Character = GetMilCharacter())
	{
		FTimerManager& Timers = Character->GetWorldTimerManager();
		Timers.ClearTimer(InvulnerableTimer);
		Timers.ClearTimer(FinishTimer);
	}
	EndInvulnerability();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMilAbility_Dodge::EndInvulnerability()
{
	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Invulnerable, 0);
	}
}

void UMilAbility_Dodge::OnDodgeFinished()
{
	Finish(false);
}

// --- Block -------------------------------------------------------------------

UMilAbility_Block::UMilAbility_Block()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Block));

	ActivationOwnedTags.AddTag(MilTags::State_Blocking);
	ActivationBlockedTags.AddTag(MilTags::State_Attacking);
	ActivationBlockedTags.AddTag(MilTags::State_Dodging);
}

void UMilAbility_Block::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	Character->SetGuardVisible(true);

	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	PreviousWalkSpeed = Movement->MaxWalkSpeed;
	Movement->MaxWalkSpeed = FMath::Min(PreviousWalkSpeed, GuardWalkSpeed);
}

void UMilAbility_Block::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (AMilCharacterBase* Character = GetMilCharacter())
	{
		Character->SetGuardVisible(false);
		if (PreviousWalkSpeed > 0.f)
		{
			Character->GetCharacterMovement()->MaxWalkSpeed = PreviousWalkSpeed;
			PreviousWalkSpeed = 0.f;
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMilAbility_Block::InputReleasedWhileActive()
{
	Finish(false);
}
