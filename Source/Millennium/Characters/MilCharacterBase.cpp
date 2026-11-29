#include "Characters/MilCharacterBase.h"

#include "Abilities/MilAttributeSet.h"
#include "Abilities/MilGameplayAbility.h"
#include "Abilities/MilGameplayEffects.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AnimationRuntime.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Game/MilFeedback.h"
#include "Materials/MaterialInterface.h"
#include "Millennium.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMilCharacterBase::AMilCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(false);
	Attributes = CreateDefaultSubobject<UMilAttributeSet>(TEXT("Attributes"));

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	// Fighters must not push the camera around when they step behind Eskil.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 620.f, 0.f);
	Movement->MaxAcceleration = 2400.f;
	Movement->BrakingDecelerationWalking = 2200.f;

	USkeletalMeshComponent* Body = GetMesh();
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(MilAssets::ShapeCube);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(MilAssets::ShapeCylinder);

	GuardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GuardMesh"));
	GuardMesh->SetupAttachment(RootComponent);
	// A bar across the chest, like a blade held up to parry. Stands in for a
	// guard animation until the real sword animations are in.
	GuardMesh->SetRelativeLocation(FVector(55.f, 0.f, 35.f));
	GuardMesh->SetRelativeScale3D(FVector(0.04f, 0.9f, 0.05f));
	GuardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GuardMesh->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		GuardMesh->SetStaticMesh(CubeMesh.Object);
	}

	// Grip placement for the placeholder skeleton, measured by
	// Tools/unreal/measure_hand_grip.py: blade out of the thumb side of the
	// right fist, shield board in front of the back of the left hand.
	RightHandItemOffset = FTransform(FRotator(76.89f, -147.12f, 117.57f), FVector(-6.82f, -0.72f, 0.12f));
	LeftHandItemOffset = FTransform(FRotator(6.03f, 95.92f, -168.33f), FVector(6.82f, 0.72f, -0.12f));

	RightHandItem = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightHandItem"));
	RightHandItem->SetupAttachment(Body, MilAssets::RightHandSocket);
	RightHandItem->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftHandItem = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftHandItem"));
	LeftHandItem->SetupAttachment(Body, MilAssets::LeftHandSocket);
	LeftHandItem->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FallbackBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackBody"));
	FallbackBody->SetupAttachment(RootComponent);
	FallbackBody->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.8f));
	FallbackBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FallbackBody->SetVisibility(false);
	if (CylinderMesh.Succeeded())
	{
		FallbackBody->SetStaticMesh(CylinderMesh.Object);
	}
}

void AMilCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystem->InitAbilityActorInfo(this, this);
	InitializeAttributes();
	SetupVisuals();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	HitLightAnim = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimHitLight);
	HitHeavyAnim = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimHitHeavy);
	DeathAnim = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimDeath);

	GrantStartupAbilities();
}

void AMilCharacterBase::InitializeAttributes()
{
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetMaxHealthAttribute(), StartMaxHealth);
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetHealthAttribute(), StartMaxHealth);
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetMaxStaminaAttribute(), StartMaxStamina);
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetStaminaAttribute(), StartMaxStamina);
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetMaxPoiseAttribute(), StartMaxPoise);
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetPoiseAttribute(), StartMaxPoise);
}

void AMilCharacterBase::SetupVisuals()
{
	USkeletalMesh* BodyMesh = MeshPath ? MilAssets::Load<USkeletalMesh>(MeshPath) : nullptr;
	UClass* AnimClass = StaticLoadClass(UAnimInstance::StaticClass(), nullptr, MilAssets::AnimClass, nullptr, LOAD_NoWarn | LOAD_Quiet);

	if (BodyMesh)
	{
		GetMesh()->SetSkeletalMeshAsset(BodyMesh);
		if (AnimClass)
		{
			GetMesh()->SetAnimInstanceClass(AnimClass);
		}
		// The placeholder animations carry root motion that would override the
		// movement of dodges and lunges. All movement is driven by code instead.
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		}
	}
	else
	{
		FallbackBody->SetVisibility(true);
		UE_LOG(LogMillennium, Warning, TEXT("%s: placeholder mesh not found. Run Tools/Setup-EpicContent.ps1. Using a stand-in body."), *GetName());
	}

	if (BodyMesh)
	{
		if (UMaterialInterface* BodyMaterial = BodyMaterialPath ? MilAssets::Load<UMaterialInterface>(BodyMaterialPath) : nullptr)
		{
			for (int32 Index = 0; Index < GetMesh()->GetNumMaterials(); ++Index)
			{
				GetMesh()->SetMaterial(Index, BodyMaterial);
			}
		}
		AttachGear(*BodyMesh);
	}

	if (UMaterialInterface* GuardMaterial = MilAssets::Load<UMaterialInterface>(MilAssets::GuardMaterial))
	{
		GuardMesh->SetMaterial(0, GuardMaterial);
	}

	if (UStaticMesh* RightMesh = RightHandMeshPath ? MilAssets::Load<UStaticMesh>(RightHandMeshPath) : nullptr)
	{
		RightHandItem->SetStaticMesh(RightMesh);
		RightHandItem->SetRelativeTransform(RightHandItemOffset);
	}
	if (UStaticMesh* LeftMesh = LeftHandMeshPath ? MilAssets::Load<UStaticMesh>(LeftHandMeshPath) : nullptr)
	{
		LeftHandItem->SetStaticMesh(LeftMesh);
		LeftHandItem->SetRelativeTransform(LeftHandItemOffset);
	}
}

void AMilCharacterBase::AttachGear(USkeletalMesh& BodyMesh)
{
	const FReferenceSkeleton& Skeleton = BodyMesh.GetRefSkeleton();
	for (const FMilGearPiece& Piece : Gear)
	{
		UStaticMesh* PieceMesh = MilAssets::Load<UStaticMesh>(Piece.MeshPath);
		const int32 BoneIndex = Skeleton.FindBoneIndex(Piece.Bone);
		if (!PieceMesh || BoneIndex == INDEX_NONE)
		{
			UE_LOG(LogMillennium, Warning, TEXT("%s: gear %s or bone %s not found."), *GetName(), Piece.MeshPath, *Piece.Bone.ToString());
			continue;
		}

		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetStaticMesh(PieceMesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetupAttachment(GetMesh(), Piece.Bone);
		// The piece is modelled in mesh space; undo where the bone sits in the reference pose.
		Component->SetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, BoneIndex).Inverse());
		Component->RegisterComponent();
		GearComponents.Add(Component);
	}
}

void AMilCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();

	if (GetStamina() < GetMaxStamina() && Now - LastStaminaUseTime >= StaminaRegenDelay)
	{
		const float Factor = HasStateTag(MilTags::State_Blocking) ? GuardStaminaRegenFactor : 1.f;
		AbilitySystem->ApplyModToAttribute(UMilAttributeSet::GetStaminaAttribute(), EGameplayModOp::Additive, StaminaRegenRate * Factor * DeltaSeconds);
	}

	if (GetPoise() < Attributes->GetMaxPoise() && Now - LastPoiseDamageTime >= PoiseResetDelay)
	{
		AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetPoiseAttribute(), Attributes->GetMaxPoise());
	}
}

bool AMilCharacterBase::IsDead() const
{
	return bDead;
}

bool AMilCharacterBase::IsStaggered() const
{
	return HasStateTag(MilTags::State_Staggered);
}

bool AMilCharacterBase::HasStateTag(const FGameplayTag& Tag) const
{
	return AbilitySystem && AbilitySystem->HasMatchingGameplayTag(Tag);
}

bool AMilCharacterBase::IsHostileTo(const AMilCharacterBase* Other) const
{
	return Other && Other != this && Team != EMilTeam::Neutral && Other->Team != EMilTeam::Neutral && Other->Team != Team;
}

float AMilCharacterBase::GetHealth() const { return Attributes->GetHealth(); }
float AMilCharacterBase::GetMaxHealth() const { return Attributes->GetMaxHealth(); }
float AMilCharacterBase::GetStamina() const { return Attributes->GetStamina(); }
float AMilCharacterBase::GetMaxStamina() const { return Attributes->GetMaxStamina(); }
float AMilCharacterBase::GetPoise() const { return Attributes->GetPoise(); }

bool AMilCharacterBase::IsInFront(const AActor* Target, float MinDot) const
{
	if (!Target)
	{
		return false;
	}
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	return FVector::DotProduct(GetActorForwardVector(), ToTarget) >= MinDot;
}

FVector AMilCharacterBase::GetDodgeDirection() const
{
	return -GetActorForwardVector();
}

EMilHitResult AMilCharacterBase::ReceiveHit(const FMilHitInfo& Hit)
{
	EMilHitResult Result = EMilHitResult::Evaded;

	if (bDead || HasStateTag(MilTags::State_Invulnerable))
	{
		OnHitReceived.Broadcast(this, Hit, Result);
		return Result;
	}

	const bool bFrontal = Hit.Attacker ? IsInFront(Hit.Attacker, 0.2f) : false;
	const double Now = GetWorld()->GetTimeSeconds();

	if (bFrontal && HasStateTag(MilTags::State_Shieldwall))
	{
		if (Now - ShieldwallStartTime <= ShieldwallPerfectWindow)
		{
			Result = EMilHitResult::PerfectBlocked;
			if (Hit.Attacker)
			{
				Hit.Attacker->Stagger(PerfectBlockStaggerDuration, true);
			}
		}
		else
		{
			Result = EMilHitResult::Blocked;
		}
	}
	else if (bFrontal && HasStateTag(MilTags::State_Blocking))
	{
		const float Cost = Hit.Damage * BlockStaminaPerDamage;
		if (!Hit.bBreaksGuard && GetStamina() >= Cost)
		{
			ConsumeStamina(Cost);
			Result = EMilHitResult::Blocked;
		}
		else
		{
			ConsumeStamina(GetStamina());
			ApplyDamageEffect(Hit.Attacker, Hit.Damage * GuardBreakDamageFactor, 0.f);
			if (bDead)
			{
				Result = EMilHitResult::Killed;
			}
			else
			{
				Result = EMilHitResult::GuardBroken;
				Stagger(FMath::Max(GuardBreakStaggerDuration, Hit.StaggerDuration), true);
			}
		}
	}
	else
	{
		ApplyDamageEffect(Hit.Attacker, Hit.Damage, Hit.PoiseDamage);
		Result = bDead ? EMilHitResult::Killed : EMilHitResult::Damaged;
		if (!bDead && Hit.StaggerDuration > 0.f)
		{
			Stagger(Hit.StaggerDuration, true);
		}
	}

	// A hit that got through shoves the victim away from the attacker.
	const float PushSpeed = Hit.PushSpeed > 0.f ? Hit.PushSpeed : KnockbackSpeed;
	if (!bDead && Hit.Attacker && PushSpeed > 0.f && (Result == EMilHitResult::Damaged || Result == EMilHitResult::GuardBroken))
	{
		const FVector Away = (GetActorLocation() - Hit.Attacker->GetActorLocation()).GetSafeNormal2D();
		ApplyPush(Away * PushSpeed, 0.12f);
	}

	// Tell the player in a word what happened to the hit.
	if (UMilFeedback* Feedback = UMilFeedback::Get(this))
	{
		const FVector TextLocation = GetActorLocation() + FVector(0.f, 0.f, 105.f);
		switch (Result)
		{
		case EMilHitResult::Blocked:
			Feedback->AddFloatingText(TextLocation, TEXT("BLOCKED"), FLinearColor(0.72f, 0.74f, 0.78f), 1.3f);
			break;
		case EMilHitResult::PerfectBlocked:
			Feedback->AddFloatingText(TextLocation, TEXT("PERFECT BLOCK"), FLinearColor(0.55f, 0.75f, 1.f), 1.6f);
			break;
		case EMilHitResult::GuardBroken:
			Feedback->AddFloatingText(TextLocation, TEXT("GUARD BROKEN"), FLinearColor(0.95f, 0.76f, 0.30f), 1.7f);
			break;
		default:
			break;
		}
	}

	OnHitTaken(Hit, Result);
	if (Hit.Attacker)
	{
		Hit.Attacker->OnHitDealt(this, Result);
	}

	OnHitReceived.Broadcast(this, Hit, Result);
	return Result;
}

void AMilCharacterBase::ApplyDamageEffect(AMilCharacterBase* Attacker, float Damage, float PoiseDamage)
{
	UAbilitySystemComponent* SourceSystem = Attacker ? Attacker->AbilitySystem.Get() : AbilitySystem.Get();
	FGameplayEffectContextHandle Context = SourceSystem->MakeEffectContext();
	FGameplayEffectSpecHandle Spec = SourceSystem->MakeOutgoingSpec(UMilGE_Damage::StaticClass(), 1.f, Context);
	if (!Spec.IsValid())
	{
		return;
	}
	Spec.Data->SetSetByCallerMagnitude(MilTags::Data_Damage, FMath::Max(0.f, Damage));
	Spec.Data->SetSetByCallerMagnitude(MilTags::Data_Poise, FMath::Max(0.f, PoiseDamage));
	AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}

void AMilCharacterBase::HandleHealthDamage(float Damage, AActor* InstigatorActor)
{
	if (!bDead && GetHealth() <= 0.f)
	{
		Die(InstigatorActor);
	}
}

void AMilCharacterBase::HandlePoiseDamage(float PoiseDamage, AActor* InstigatorActor)
{
	LastPoiseDamageTime = GetWorld()->GetTimeSeconds();

	if (!bDead && GetPoise() <= 0.f)
	{
		AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetPoiseAttribute(), Attributes->GetMaxPoise());
		Stagger(PoiseBreakStaggerDuration, true);
	}
}

void AMilCharacterBase::Stagger(float Duration, bool bHeavy)
{
	if (bDead)
	{
		return;
	}

	AbilitySystem->CancelAllAbilities();
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Staggered, 1);
	PlayAnimation(bHeavy ? HitHeavyAnim : HitLightAnim, 1.f, 0.05f, 0.2f);
	GetWorldTimerManager().SetTimer(StaggerTimer, this, &AMilCharacterBase::EndStagger, FMath::Max(0.05f, Duration * StaggerDurationScale), false);
}

void AMilCharacterBase::EndStagger()
{
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Staggered, 0);
}

void AMilCharacterBase::ConsumeStamina(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	AbilitySystem->ApplyModToAttribute(UMilAttributeSet::GetStaminaAttribute(), EGameplayModOp::Additive, -Amount);
	LastStaminaUseTime = GetWorld()->GetTimeSeconds();
}

void AMilCharacterBase::RestoreToFull()
{
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetStaminaAttribute(), Attributes->GetMaxStamina());
	AbilitySystem->SetNumericAttributeBase(UMilAttributeSet::GetPoiseAttribute(), Attributes->GetMaxPoise());
}

void AMilCharacterBase::Die(AActor* Killer)
{
	if (bDead)
	{
		return;
	}
	bDead = true;

	AbilitySystem->CancelAllAbilities();
	GetWorldTimerManager().ClearTimer(StaggerTimer);
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Staggered, 0);
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Dead, 1);
	SetGuardVisible(false);

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	if (DeathAnim)
	{
		// The placeholder death animation only covers the start of the fall;
		// the body goes limp partway through it.
		PlayAnimation(DeathAnim, 1.f, 0.1f, 0.f);
		const float LimpAfter = FMath::Max(0.1f, DeathAnim->GetPlayLength() * 0.6f);
		GetWorldTimerManager().SetTimer(DeathPoseTimer, this, &AMilCharacterBase::FreezeDeathPose, LimpAfter, false);
	}
	else
	{
		FreezeDeathPose();
	}

	UE_LOG(LogMillennium, Log, TEXT("%s died (killer: %s)."), *GetName(), *GetNameSafe(Killer));
	OnDeath.Broadcast(this);
}

void AMilCharacterBase::FreezeDeathPose()
{
	USkeletalMeshComponent* Body = GetMesh();
	if (Body->GetSkeletalMeshAsset() && Body->GetPhysicsAsset())
	{
		// Ragdoll: the body falls and stays where it lands.
		Body->SetCollisionProfileName(TEXT("Ragdoll"));
		Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Body->SetAllBodiesSimulatePhysics(true);
		Body->WakeAllRigidBodies();
	}
	else
	{
		Body->bPauseAnims = true;
	}
}

void AMilCharacterBase::GrantAbility(TSubclassOf<UGameplayAbility> AbilityClass, const FGameplayTag& Tag)
{
	if (!AbilityClass || !Tag.IsValid())
	{
		return;
	}
	const FGameplayAbilitySpecHandle Handle = AbilitySystem->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
	AbilityHandles.Add(Tag, Handle);
}

bool AMilCharacterBase::TryActivateAbilityByTag(const FGameplayTag& Tag)
{
	const FGameplayAbilitySpecHandle* Handle = AbilityHandles.Find(Tag);
	return Handle && AbilitySystem->TryActivateAbility(*Handle);
}

void AMilCharacterBase::CancelAbilityByTag(const FGameplayTag& Tag)
{
	if (const FGameplayAbilitySpecHandle* Handle = AbilityHandles.Find(Tag))
	{
		AbilitySystem->CancelAbilityHandle(*Handle);
	}
}

bool AMilCharacterBase::IsAbilityActive(const FGameplayTag& Tag) const
{
	const FGameplayAbilitySpecHandle* Handle = AbilityHandles.Find(Tag);
	if (!Handle)
	{
		return false;
	}
	const FGameplayAbilitySpec* Spec = AbilitySystem->FindAbilitySpecFromHandle(*Handle);
	return Spec && Spec->IsActive();
}

UMilGameplayAbility* AMilCharacterBase::GetActiveAbility(const FGameplayTag& Tag) const
{
	const FGameplayAbilitySpecHandle* Handle = AbilityHandles.Find(Tag);
	if (!Handle)
	{
		return nullptr;
	}
	const FGameplayAbilitySpec* Spec = AbilitySystem->FindAbilitySpecFromHandle(*Handle);
	return (Spec && Spec->IsActive()) ? Cast<UMilGameplayAbility>(Spec->GetPrimaryInstance()) : nullptr;
}

float AMilCharacterBase::GetCooldownRemaining(const FGameplayTag& CooldownTag) const
{
	const FGameplayTagContainer QueryTags(CooldownTag);
	const TArray<float> Times = AbilitySystem->GetActiveEffectsTimeRemaining(FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(QueryTags));
	float Longest = 0.f;
	for (const float Time : Times)
	{
		Longest = FMath::Max(Longest, Time);
	}
	return Longest;
}

UAnimMontage* AMilCharacterBase::PlayAnimation(UAnimSequenceBase* Animation, float PlayRate, float BlendIn, float BlendOut)
{
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Animation || !AnimInstance)
	{
		return nullptr;
	}
	return AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), BlendIn, BlendOut, PlayRate, 1, -1.f, 0.f);
}

void AMilCharacterBase::StopAnimation(float BlendOut)
{
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->Montage_Stop(BlendOut);
	}
}

void AMilCharacterBase::SetGuardVisible(bool bVisible)
{
	// Characters that carry a shield do not need the stand-in guard marker.
	GuardMesh->SetVisibility(bVisible && LeftHandItem->GetStaticMesh() == nullptr);
}

void AMilCharacterBase::ApplyPush(const FVector& Velocity, float Duration)
{
	if (Duration <= 0.f || Velocity.IsNearlyZero())
	{
		return;
	}

	TSharedPtr<FRootMotionSource_ConstantForce> Source = MakeShared<FRootMotionSource_ConstantForce>();
	Source->InstanceName = TEXT("MilPush");
	Source->AccumulateMode = ERootMotionAccumulateMode::Override;
	Source->Priority = 5;
	Source->Force = Velocity;
	Source->Duration = Duration;
	Source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Source->FinishVelocityParams.ClampVelocity = 150.f;
	GetCharacterMovement()->ApplyRootMotionSource(Source);
}
