#include "Abilities/MilAbility_Echo.h"

#include "Abilities/MilGameplayEffects.h"
#include "AbilitySystemComponent.h"
#include "Characters/MilCharacterBase.h"
#include "Characters/MilEchoActor.h"
#include "Characters/MilPlayerCharacter.h"
#include "Core/MilGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Game/MilFeedback.h"
#include "Game/MilRunState.h"
#include "TimerManager.h"

// --- Base --------------------------------------------------------------------

UMilAbility_Echo::UMilAbility_Echo()
{
	ActivationBlockedTags.AddTag(MilTags::State_EchoSuppressed);
}

bool UMilAbility_Echo::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// An echo can only be called once Eskil has remembered the comrade. Worlds
	// without a playthrough, such as test worlds, have every echo available.
	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	const UGameInstance* GameInstance = Avatar ? Avatar->GetGameInstance() : nullptr;
	const UMilRunState* RunState = GameInstance ? GameInstance->GetSubsystem<UMilRunState>() : nullptr;
	return !RunState || RunState->IsEchoUnlocked(EchoName);
}

void UMilAbility_Echo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMilCharacterBase* Character = GetMilCharacter();
	if (!Character || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// The debt counter: every call of an echo is remembered.
	if (const UGameInstance* GameInstance = Character->GetGameInstance())
	{
		if (UMilRunState* RunState = GameInstance->GetSubsystem<UMilRunState>())
		{
			RunState->RecordEchoUse(EchoName);
		}
	}

	PerformEcho(Character);
}

AMilEchoActor* UMilAbility_Echo::SpawnEcho(AMilCharacterBase* Character, const FVector& LocalOffset, float LocalYaw, bool bWithShield, float Lifetime)
{
	UWorld* World = Character ? Character->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	const FTransform CharacterTransform = Character->GetActorTransform();
	const FVector Location = CharacterTransform.TransformPosition(LocalOffset);
	const FRotator Rotation(0.f, Character->GetActorRotation().Yaw + LocalYaw, 0.f);

	FActorSpawnParameters Params;
	Params.Owner = Character;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMilEchoActor* Echo = World->SpawnActor<AMilEchoActor>(AMilEchoActor::StaticClass(), Location, Rotation, Params);
	if (Echo)
	{
		Echo->InitEcho(EchoName, bWithShield, Lifetime);
		Echo->AttachToActor(Character, FAttachmentTransformRules::KeepWorldTransform);
	}
	return Echo;
}

// --- Hale --------------------------------------------------------------------

UMilAbility_EchoHale::UMilAbility_EchoHale()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Echo_Hale));

	EchoName = TEXT("Hale");
	CooldownDuration = 8.f;
	CooldownTags.AddTag(MilTags::Cooldown_Echo_Hale);
}

void UMilAbility_EchoHale::PerformEcho(AMilCharacterBase* Character)
{
	Character->ShieldwallStartTime = Character->GetWorld()->GetTimeSeconds();

	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Shieldwall, 1);
	}

	// The ghost appears close to Eskil and surges forward with the shield.
	ShieldEcho = SpawnEcho(Character, FVector(55.f, 0.f, 0.f), 0.f, true, ShieldDuration);
	if (AMilEchoActor* Echo = ShieldEcho.Get())
	{
		Echo->Lunge(70.f, 0.12f);
	}

	const FVector Ground = Character->GetActorLocation() + Character->GetActorForwardVector() * 110.f - FVector(0.f, 0.f, 90.f);
	AMilEchoPulse::Spawn(Character->GetWorld(), Ground, BashRange, 0.38f, FLinearColor(0.55f, 0.75f, 1.f), 9000.f);
	if (AMilPlayerCharacter* Player = Cast<AMilPlayerCharacter>(Character))
	{
		Player->AddCameraShake(6.f);
	}

	Character->GetWorldTimerManager().SetTimer(ShieldTimer, this, &UMilAbility_EchoHale::OnShieldExpired, ShieldDuration, false);

	// The bash comes last, so the shield is fully up when its hits resolve.
	LastBashHits = Bash(Character);
}

int32 UMilAbility_EchoHale::Bash(AMilCharacterBase* Character)
{
	UWorld* World = Character->GetWorld();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MilEchoBash), false, Character);
	World->OverlapMultiByObjectType(Overlaps, Character->GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(BashRange), Params);

	TArray<AMilCharacterBase*> Targets;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AMilCharacterBase* Target = Cast<AMilCharacterBase>(Overlap.GetActor());
		if (Target && !Target->IsDead() && Character->IsHostileTo(Target) && Character->IsInFront(Target, 0.2f))
		{
			Targets.AddUnique(Target);
		}
	}

	FMilHitInfo Hit;
	Hit.Attacker = Character;
	Hit.Damage = BashDamage;
	Hit.bBreaksGuard = true;
	Hit.StaggerDuration = BashStagger;
	Hit.PushSpeed = BashPushSpeed;
	for (AMilCharacterBase* Target : Targets)
	{
		Target->ReceiveHit(Hit);
	}
	return Targets.Num();
}

void UMilAbility_EchoHale::OnShieldExpired()
{
	Finish(false);
}

void UMilAbility_EchoHale::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (const AMilCharacterBase* Character = GetMilCharacter())
	{
		Character->GetWorldTimerManager().ClearTimer(ShieldTimer);
	}
	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Shieldwall, 0);
	}
	if (AMilEchoActor* Echo = ShieldEcho.Get())
	{
		Echo->Destroy();
	}
	ShieldEcho.Reset();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Runa --------------------------------------------------------------------

UMilAbility_EchoRuna::UMilAbility_EchoRuna()
{
	SetAssetTags(FGameplayTagContainer(MilTags::Ability_Echo_Runa));

	EchoName = TEXT("Runa");
	CooldownDuration = 20.f;
	CooldownTags.AddTag(MilTags::Cooldown_Echo_Runa);
}

bool UMilAbility_EchoRuna::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// Calling her without a wound would only waste the cooldown.
	const AMilCharacterBase* Character = ActorInfo ? Cast<AMilCharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Character && Character->GetHealth() < Character->GetMaxHealth() - 0.5f;
}

void UMilAbility_EchoRuna::PerformEcho(AMilCharacterBase* Character)
{
	const float HealthBefore = Character->GetHealth();

	// First her hands: a part of the healing arrives at once.
	FGameplayEffectSpecHandle Instant = MakeOutgoingGameplayEffectSpec(UMilGE_Heal::StaticClass(), 1.f);
	if (Instant.IsValid())
	{
		Instant.Data->SetSetByCallerMagnitude(MilTags::Data_Heal, InstantHeal);
		ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, Instant);
	}

	// Then the bandage: the effect heals when it is applied and once per period,
	// including the moment it expires.
	const int32 TickCount = FMath::FloorToInt32(HealDuration / UMilGE_Mend::MendPeriod) + 1;
	const float HealPerTick = HealTotal / FMath::Max(1, TickCount);

	FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(UMilGE_Mend::StaticClass(), 1.f);
	if (Spec.IsValid())
	{
		Spec.Data->DynamicGrantedTags.AddTag(MilTags::Effect_Mend);
		Spec.Data->SetSetByCallerMagnitude(MilTags::Data_Duration, HealDuration);
		Spec.Data->SetSetByCallerMagnitude(MilTags::Data_Heal, HealPerTick);
		ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, Spec);
	}

	SpawnEcho(Character, FVector(0.f, 85.f, 0.f), -90.f, false, 1.8f);

	const FVector Ground = Character->GetActorLocation() - FVector(0.f, 0.f, 90.f);
	AMilEchoPulse::Spawn(Character->GetWorld(), Ground, 170.f, 0.6f, FLinearColor(0.55f, 1.f, 0.62f), 7000.f);

	if (UMilFeedback* Feedback = UMilFeedback::Get(Character))
	{
		const int32 Gained = FMath::RoundToInt32(Character->GetHealth() - HealthBefore);
		Feedback->AddFloatingText(Character->GetActorLocation() + FVector(0.f, 0.f, 115.f), FString::Printf(TEXT("+%d"), Gained), FLinearColor(0.50f, 0.95f, 0.55f), 1.8f);
	}

	Finish(false);
}
