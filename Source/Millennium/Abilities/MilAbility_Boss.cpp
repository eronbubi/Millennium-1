#include "Abilities/MilAbility_Boss.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Characters/MilCharacterBase.h"
#include "Characters/MilEchoActor.h"
#include "Characters/MilPlayerCharacter.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Game/MilFeedback.h"
#include "TimerManager.h"

namespace
{
	const FLinearColor WarningColor(1.f, 0.18f, 0.06f);

	/** Hostile characters within Radius of Center. */
	TArray<AMilCharacterBase*> FindHostiles(AMilCharacterBase& Attacker, const FVector& Center, float Radius)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(MilBossHit), false, &Attacker);
		Attacker.GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);

		TArray<AMilCharacterBase*> Targets;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AMilCharacterBase* Target = Cast<AMilCharacterBase>(Overlap.GetActor());
			if (Target && !Target->IsDead() && Attacker.IsHostileTo(Target))
			{
				Targets.AddUnique(Target);
			}
		}
		return Targets;
	}

	FVector Ground(const AMilCharacterBase& Character)
	{
		return Character.GetActorLocation() - FVector(0.f, 0.f, 92.f);
	}

	void SetAttacking(UAbilitySystemComponent* System, bool bAttacking)
	{
		if (System)
		{
			System->SetLooseGameplayTagCount(MilTags::State_Attacking, bAttacking ? 1 : 0);
		}
	}
}

// --- Slam --------------------------------------------------------------------

UMilAbility_Slam::UMilAbility_Slam()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Slam));
	ActivationBlockedTags.AddTag(MilTags::State_Attacking);
	CooldownDuration = 7.f;
	CooldownTags.AddTag(MilTags::Cooldown_Slam);
}

void UMilAbility_Slam::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	SetAttacking(GetAbilitySystemComponentFromActorInfo(), true);
	Character->FaceAttackDirection();
	if (UAnimSequenceBase* Animation = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimHeavyAttack))
	{
		// Slowed so the swing comes down when the ring has spread.
		const float Rate = Animation->GetPlayLength() * 0.63f / WindUp;
		Character->PlayAnimation(Animation, Rate, 0.1f, 0.25f);
	}

	// The warning: a red ring spreading to the reach of the slam.
	AMilEchoPulse::Spawn(Character->GetWorld(), Ground(*Character), Radius, WindUp, WarningColor, 120.f);

	for (AMilCharacterBase* Target : FindHostiles(*Character, Character->GetActorLocation(), Radius * 2.f))
	{
		if (Target->IsPlayerControlled())
		{
			if (UMilFeedback* Feedback = UMilFeedback::Get(Character))
			{
				Feedback->ShowHint(TEXT("slam"), TEXT("A red ring means a slam is coming. Dodge [Space] out of it or through it."), 6.f, 2);
			}
		}
	}

	FTimerManager& Timers = Character->GetWorldTimerManager();
	Timers.SetTimer(StrikeTimer, this, &UMilAbility_Slam::Strike, WindUp, false);
	Timers.SetTimer(EndTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { Finish(false); }), WindUp + Recovery, false);
}

void UMilAbility_Slam::Strike()
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !IsActive())
	{
		return;
	}

	AMilEchoPulse::Spawn(Character->GetWorld(), Ground(*Character), Radius * 1.15f, 0.35f, WarningColor, 400.f);

	FMilHitInfo Hit;
	Hit.Attacker = Character;
	Hit.Damage = Damage;
	Hit.PoiseDamage = 40.f;
	Hit.bBreaksGuard = true;
	Hit.StaggerDuration = StaggerDuration;
	Hit.PushSpeed = PushSpeed;

	const TArray<AMilCharacterBase*> Targets = FindHostiles(*Character, Character->GetActorLocation(), Radius);
	LastHits = Targets.Num();
	for (AMilCharacterBase* Target : Targets)
	{
		Target->ReceiveHit(Hit);
	}
	for (AMilCharacterBase* Target : FindHostiles(*Character, Character->GetActorLocation(), Radius * 3.f))
	{
		if (AMilPlayerCharacter* Player = Cast<AMilPlayerCharacter>(Target))
		{
			Player->AddCameraShake(10.f);
		}
	}
}

void UMilAbility_Slam::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (const AMilCharacterBase* Character = GetMilCharacter())
	{
		Character->GetWorldTimerManager().ClearTimer(StrikeTimer);
		Character->GetWorldTimerManager().ClearTimer(EndTimer);
	}
	SetAttacking(GetAbilitySystemComponentFromActorInfo(), false);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Charge ------------------------------------------------------------------

UMilAbility_Charge::UMilAbility_Charge()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Attack_Charge));
	ActivationBlockedTags.AddTag(MilTags::State_Attacking);
	CooldownDuration = 9.f;
	CooldownTags.AddTag(MilTags::Cooldown_Charge);
}

void UMilAbility_Charge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	bHasHit = false;
	SetAttacking(GetAbilitySystemComponentFromActorInfo(), true);
	Character->FaceAttackDirection();
	AMilEchoPulse::Spawn(Character->GetWorld(), Ground(*Character), 140.f, WindUp, WarningColor, 150.f);
	if (UAnimSequenceBase* Animation = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimHeavyAttack))
	{
		Character->PlayAnimation(Animation, Animation->GetPlayLength() * 0.5f / (WindUp + RunTime), 0.1f, 0.2f);
	}
	Character->GetWorldTimerManager().SetTimer(PhaseTimer, this, &UMilAbility_Charge::StartRun, WindUp, false);
}

void UMilAbility_Charge::StartRun()
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !IsActive())
	{
		return;
	}
	Character->FaceAttackDirection();
	Character->ApplyPush(Character->GetActorForwardVector() * RunSpeed, RunTime);

	FTimerManager& Timers = Character->GetWorldTimerManager();
	Timers.SetTimer(HitTimer, this, &UMilAbility_Charge::CheckHit, 0.04f, true);
	Timers.SetTimer(PhaseTimer, this, &UMilAbility_Charge::StopRun, RunTime, false);
}

void UMilAbility_Charge::CheckHit()
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || bHasHit)
	{
		return;
	}
	const FVector Front = Character->GetActorLocation() + Character->GetActorForwardVector() * 90.f;
	for (AMilCharacterBase* Target : FindHostiles(*Character, Front, 110.f))
	{
		bHasHit = true;
		FMilHitInfo Hit;
		Hit.Attacker = Character;
		Hit.Damage = Damage;
		Hit.PoiseDamage = 35.f;
		Hit.StaggerDuration = 0.6f;
		Hit.PushSpeed = 1100.f;
		Target->ReceiveHit(Hit);
		break;
	}
}

void UMilAbility_Charge::StopRun()
{
	if (AMilCharacterBase* Character = GetMilCharacter())
	{
		Character->GetWorldTimerManager().ClearTimer(HitTimer);
		Character->GetWorldTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { Finish(false); }), Recovery, false);
	}
}

void UMilAbility_Charge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (const AMilCharacterBase* Character = GetMilCharacter())
	{
		Character->GetWorldTimerManager().ClearTimer(PhaseTimer);
		Character->GetWorldTimerManager().ClearTimer(HitTimer);
	}
	SetAttacking(GetAbilitySystemComponentFromActorInfo(), false);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
