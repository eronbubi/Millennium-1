#include "Abilities/MilAbility_Echo.h"

#include "Abilities/MilGameplayEffects.h"
#include "AbilitySystemComponent.h"
#include "Characters/MilCharacterBase.h"
#include "Characters/MilEchoActor.h"
#include "Core/MilGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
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
	CooldownDuration = 6.f;
	CooldownTags.AddTag(MilTags::Cooldown_Echo_Hale);
}

void UMilAbility_EchoHale::PerformEcho(AMilCharacterBase* Character)
{
	Character->ShieldwallStartTime = Character->GetWorld()->GetTimeSeconds();

	if (UAbilitySystemComponent* System = GetAbilitySystemComponentFromActorInfo())
	{
		System->SetLooseGameplayTagCount(MilTags::State_Shieldwall, 1);
	}

	ShieldEcho = SpawnEcho(Character, FVector(95.f, 0.f, 0.f), 0.f, true, ShieldDuration);
	Character->GetWorldTimerManager().SetTimer(ShieldTimer, this, &UMilAbility_EchoHale::OnShieldExpired, ShieldDuration, false);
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

void UMilAbility_EchoRuna::PerformEcho(AMilCharacterBase* Character)
{
	// The effect heals when it is applied and then once per period, including
	// the moment it expires.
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

	SpawnEcho(Character, FVector(0.f, 85.f, 0.f), -90.f, false, 1.6f);
	Finish(false);
}
