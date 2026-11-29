#include "Characters/MilPlayerCharacter.h"

#include "Abilities/MilAbility_Defense.h"
#include "Abilities/MilAbility_Echo.h"
#include "Abilities/MilAbility_Melee.h"
#include "Camera/CameraComponent.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Game/MilFeedback.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Millennium.h"

AMilPlayerCharacter::AMilPlayerCharacter()
{
	Team = EMilTeam::Player;
	DisplayName = FText::FromString(TEXT("Eskil"));
	MeshPath = MilAssets::PlayerMesh;
	RightHandMeshPath = MilAssets::SwordMesh;
	// A soldier of a thousand years ago: worn leather, a travel cloak, one old pauldron.
	BodyMaterialPath = MilAssets::BodyEskil;
	Gear = { { MilAssets::GearEskilCloak, TEXT("spine_05") }, { MilAssets::GearEskilPauldron, TEXT("upperarm_l") },
		{ MilAssets::GearBelt, TEXT("pelvis") } };

	StartMaxHealth = 100.f;
	StartMaxStamina = 100.f;
	StartMaxPoise = 30.f;
	WalkSpeed = 520.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 70.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void AMilPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	BaseCameraOffset = CameraBoom->SocketOffset;
}

// --- Hit feedback ------------------------------------------------------------

void AMilPlayerCharacter::OnHitDealt(AMilCharacterBase* Victim, EMilHitResult Result)
{
	switch (Result)
	{
	case EMilHitResult::Damaged:
		RequestHitStop(0.05f);
		AddCameraShake(4.f);
		break;
	case EMilHitResult::Killed:
		RequestHitStop(0.11f);
		AddCameraShake(9.f);
		break;
	case EMilHitResult::GuardBroken:
		RequestHitStop(0.08f);
		AddCameraShake(6.f);
		break;
	case EMilHitResult::Blocked:
	case EMilHitResult::PerfectBlocked:
		AddCameraShake(3.f);
		if (UMilFeedback* Feedback = UMilFeedback::Get(this))
		{
			Feedback->ShowHint(TEXT("guard"), TEXT("A raised shield stops light attacks. A heavy attack [F] breaks the guard."), 7.f, 2);
		}
		break;
	default:
		break;
	}
}

void AMilPlayerCharacter::OnHitTaken(const FMilHitInfo& Hit, EMilHitResult Result)
{
	switch (Result)
	{
	case EMilHitResult::Damaged:
	case EMilHitResult::Killed:
		RequestHitStop(0.07f);
		AddCameraShake(10.f);
		break;
	case EMilHitResult::GuardBroken:
		RequestHitStop(0.10f);
		AddCameraShake(12.f);
		break;
	case EMilHitResult::PerfectBlocked:
		RequestHitStop(0.14f);
		AddCameraShake(7.f);
		break;
	case EMilHitResult::Blocked:
		AddCameraShake(4.f);
		break;
	default:
		break;
	}
}

void AMilPlayerCharacter::RequestHitStop(float RealSeconds)
{
	// Only when a person or the playtest bot plays: automated tests advance
	// time themselves and must not be slowed down.
	if (!IsPlayerControlled() || RealSeconds <= 0.f)
	{
		return;
	}
	HitStopEndRealTime = FMath::Max(HitStopEndRealTime, GetWorld()->GetRealTimeSeconds() + RealSeconds);
	UGameplayStatics::SetGlobalTimeDilation(this, 0.06f);
}

void AMilPlayerCharacter::AddCameraShake(float Strength)
{
	CameraShakeStrength = FMath::Max(CameraShakeStrength, Strength);
}

void AMilPlayerCharacter::GrantStartupAbilities()
{
	GrantAbility(UMilAbility_LightAttack::StaticClass(), MilTags::Ability_Attack_Light);
	GrantAbility(UMilAbility_HeavyAttack::StaticClass(), MilTags::Ability_Attack_Heavy);
	GrantAbility(UMilAbility_Dodge::StaticClass(), MilTags::Ability_Dodge);
	GrantAbility(UMilAbility_Block::StaticClass(), MilTags::Ability_Block);
	GrantAbility(UMilAbility_EchoHale::StaticClass(), MilTags::Ability_Echo_Hale);
	GrantAbility(UMilAbility_EchoRuna::StaticClass(), MilTags::Ability_Echo_Runa);
}

// --- Tick --------------------------------------------------------------------

void AMilPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HitStopEndRealTime > 0.0 && GetWorld()->GetRealTimeSeconds() >= HitStopEndRealTime)
	{
		HitStopEndRealTime = 0.0;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	}

	if (CameraShakeStrength > 0.1f)
	{
		const FVector Jitter(0.f, FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f));
		CameraBoom->SocketOffset = BaseCameraOffset + Jitter * CameraShakeStrength;
		CameraShakeStrength = FMath::FInterpTo(CameraShakeStrength, 0.f, DeltaSeconds, 12.f);
	}
	else if (CameraShakeStrength > 0.f)
	{
		CameraShakeStrength = 0.f;
		CameraBoom->SocketOffset = BaseCameraOffset;
	}

	// A wall right behind Eskil pushes the camera into him. Hide his body then,
	// instead of showing it from the inside.
	const FVector Chest = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const bool bCameraInside = FVector::DistSquared(FollowCamera->GetComponentLocation(), Chest) < FMath::Square(CameraHideDistance);
	if (bCameraInside != bBodyHiddenFromCamera)
	{
		bBodyHiddenFromCamera = bCameraInside;
		GetMesh()->SetOwnerNoSee(bCameraInside);
		RightHandItem->SetOwnerNoSee(bCameraInside);
		LeftHandItem->SetOwnerNoSee(bCameraInside);
	}

	if (IsDead())
	{
		return;
	}

	if (!StickLookAxis.IsNearlyZero())
	{
		InputLook(FVector2D(StickLookAxis.X * StickTurnRate.X, StickLookAxis.Y * StickTurnRate.Y) * DeltaSeconds);
	}

	if (CanMove() && !MoveAxis.IsNearlyZero() && Controller)
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FRotationMatrix YawMatrix(YawRotation);
		AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), MoveAxis.Y);
		AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), MoveAxis.X);
	}

	UpdateLockOn(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();

	if (BufferedTag.IsValid())
	{
		if (Now > BufferedUntil || TryActivateAbilityByTag(BufferedTag))
		{
			BufferedTag = FGameplayTag();
		}
	}

	if (bBlockHeld && !IsAbilityActive(MilTags::Ability_Block))
	{
		TryActivateAbilityByTag(MilTags::Ability_Block);
	}
}

bool AMilPlayerCharacter::CanMove() const
{
	return !IsDead() && !IsStaggered() && !HasStateTag(MilTags::State_Attacking) && !HasStateTag(MilTags::State_Dodging);
}

FVector AMilPlayerCharacter::GetInputWorldDirection() const
{
	if (MoveAxis.IsNearlyZero() || !Controller)
	{
		return FVector::ZeroVector;
	}
	const FRotationMatrix YawMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
	return (YawMatrix.GetUnitAxis(EAxis::X) * MoveAxis.Y + YawMatrix.GetUnitAxis(EAxis::Y) * MoveAxis.X).GetSafeNormal2D();
}

void AMilPlayerCharacter::FaceAttackDirection()
{
	FVector Direction = FVector::ZeroVector;

	if (const AMilCharacterBase* Target = LockTarget.Get())
	{
		Direction = Target->GetActorLocation() - GetActorLocation();
	}
	else
	{
		Direction = GetInputWorldDirection();
		if (Direction.IsNearlyZero())
		{
			// No lock and no input: lean towards an enemy that is right in front.
			if (const AMilCharacterBase* Nearest = FindNearestHostile(320.f))
			{
				if (IsInFront(Nearest, 0.f))
				{
					Direction = Nearest->GetActorLocation() - GetActorLocation();
				}
			}
		}
	}

	Direction.Z = 0.f;
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
}

FVector AMilPlayerCharacter::GetDodgeDirection() const
{
	const FVector InputDirection = GetInputWorldDirection();
	return InputDirection.IsNearlyZero() ? -GetActorForwardVector() : InputDirection;
}

// --- Lock-on -----------------------------------------------------------------

void AMilPlayerCharacter::ToggleLockOn()
{
	if (LockTarget.IsValid())
	{
		LockTarget.Reset();
	}
	else
	{
		LockTarget = FindLockTarget();
	}
}

void AMilPlayerCharacter::UpdateLockOn(float DeltaSeconds)
{
	AMilCharacterBase* Target = LockTarget.Get();

	if (Target && (Target->IsDead() || FVector::Dist(Target->GetActorLocation(), GetActorLocation()) > LockOnBreakRange))
	{
		// Move on to the next enemy instead of dropping the lock in the middle of a fight.
		Target = FindNearestHostile(LockOnRange);
		LockTarget = Target;
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Target || !Controller)
	{
		Movement->bOrientRotationToMovement = true;
		return;
	}

	Movement->bOrientRotationToMovement = false;

	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();

	// Look along the line to the target, a little from above. The camera sits
	// lower when the target is far away, so distant enemies stay in view.
	FRotator DesiredView(0.f, ToTarget.Rotation().Yaw, 0.f);
	DesiredView.Pitch = FMath::GetMappedRangeValueClamped(FVector2D(150.f, 1200.f), FVector2D(-18.f, -8.f), ToTarget.Size2D());
	Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), DesiredView, DeltaSeconds, 9.f));

	if (CanMove())
	{
		const FRotator Facing(0.f, ToTarget.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 12.f));
	}
}

AMilCharacterBase* AMilPlayerCharacter::FindLockTarget() const
{
	if (!Controller)
	{
		return FindNearestHostile(LockOnRange);
	}

	const FVector ViewDirection = Controller->GetControlRotation().Vector().GetSafeNormal2D();
	AMilCharacterBase* Best = nullptr;
	float BestScore = -FLT_MAX;

	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		AMilCharacterBase* Candidate = *It;
		if (!IsHostileTo(Candidate) || Candidate->IsDead())
		{
			continue;
		}
		const FVector ToCandidate = Candidate->GetActorLocation() - GetActorLocation();
		const float Distance = ToCandidate.Size2D();
		if (Distance > LockOnRange)
		{
			continue;
		}
		const float Alignment = FVector::DotProduct(ViewDirection, ToCandidate.GetSafeNormal2D());
		if (Alignment < 0.2f)
		{
			continue;
		}
		// Prefer what the camera looks at, then what is close.
		const float Score = Alignment * 2.f - Distance / LockOnRange;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}

	return Best ? Best : FindNearestHostile(LockOnRange * 0.5f);
}

AMilCharacterBase* AMilPlayerCharacter::FindNearestHostile(float MaxDistance) const
{
	AMilCharacterBase* Nearest = nullptr;
	float NearestDistance = MaxDistance;

	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		AMilCharacterBase* Candidate = *It;
		if (!IsHostileTo(Candidate) || Candidate->IsDead())
		{
			continue;
		}
		const float Distance = FVector::Dist2D(Candidate->GetActorLocation(), GetActorLocation());
		if (Distance <= NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Candidate;
		}
	}
	return Nearest;
}

// --- Input entry points ------------------------------------------------------

void AMilPlayerCharacter::InputMove(const FVector2D& Axis)
{
	MoveAxis = Axis.ClampAxes(-1.f, 1.f);
}

void AMilPlayerCharacter::InputLook(const FVector2D& Degrees)
{
	// While locked on, the camera follows the target.
	if (!Controller || LockTarget.IsValid())
	{
		return;
	}
	FRotator View = Controller->GetControlRotation().GetNormalized();
	View.Yaw += Degrees.X;
	View.Pitch = FMath::Clamp(View.Pitch + Degrees.Y, -55.f, 35.f);
	View.Roll = 0.f;
	Controller->SetControlRotation(View);
}

void AMilPlayerCharacter::PressAbility(const FGameplayTag& Tag)
{
	if (IsDead())
	{
		return;
	}

	if (Tag == MilTags::Ability_Block)
	{
		bBlockHeld = true;
		TryActivateAbilityByTag(Tag);
		return;
	}

	if (UMilGameplayAbility* Active = GetActiveAbility(Tag))
	{
		Active->InputPressedWhileActive();
		return;
	}

	if (TryActivateAbilityByTag(Tag))
	{
		BufferedTag = FGameplayTag();
		return;
	}

	// An echo that is not ready is not buffered: the player is told why instead.
	if (Tag.MatchesTag(MilTags::Ability_Echo))
	{
		if (UMilFeedback* Feedback = UMilFeedback::Get(this))
		{
			const bool bRuna = Tag == MilTags::Ability_Echo_Runa;
			Feedback->NotifyEchoRefused(bRuna ? TEXT("Runa") : TEXT("Hale"));
			if (bRuna && GetCooldownRemaining(MilTags::Cooldown_Echo_Runa) <= 0.f && GetHealth() >= GetMaxHealth() - 0.5f)
			{
				Feedback->ShowHint(TEXT("runa_full"), TEXT("Runa mends wounds. You have none right now."), 4.f, 2);
			}
		}
		return;
	}

	BufferedTag = Tag;
	BufferedUntil = GetWorld()->GetTimeSeconds() + InputBufferTime;
}

void AMilPlayerCharacter::ReleaseAbility(const FGameplayTag& Tag)
{
	if (Tag == MilTags::Ability_Block)
	{
		bBlockHeld = false;
	}
	if (UMilGameplayAbility* Active = GetActiveAbility(Tag))
	{
		Active->InputReleasedWhileActive();
	}
}

// --- Input setup -------------------------------------------------------------

void AMilPlayerCharacter::CreateInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};

	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookMouseAction = MakeAction(TEXT("IA_LookMouse"), EInputActionValueType::Axis2D);
	LookStickAction = MakeAction(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	LightAction = MakeAction(TEXT("IA_LightAttack"), EInputActionValueType::Boolean);
	HeavyAction = MakeAction(TEXT("IA_HeavyAttack"), EInputActionValueType::Boolean);
	DodgeAction = MakeAction(TEXT("IA_Dodge"), EInputActionValueType::Boolean);
	BlockAction = MakeAction(TEXT("IA_Block"), EInputActionValueType::Boolean);
	EchoHaleAction = MakeAction(TEXT("IA_EchoHale"), EInputActionValueType::Boolean);
	EchoRunaAction = MakeAction(TEXT("IA_EchoRuna"), EInputActionValueType::Boolean);
	LockAction = MakeAction(TEXT("IA_LockOn"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Millennium"));
	UInputMappingContext* Context = MappingContext;

	// A key gives a value on the X axis. Swizzle moves it to Y, Negate flips it.
	auto MapMoveKey = [Context, this](FKey Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(MoveAction, Key);
		if (bSwizzle)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	};

	MapMoveKey(EKeys::W, true, false);
	MapMoveKey(EKeys::S, true, true);
	MapMoveKey(EKeys::D, false, false);
	MapMoveKey(EKeys::A, false, true);

	Context->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
	Context->MapKey(LookStickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Context));
	Context->MapKey(LookMouseAction, EKeys::Mouse2D);

	Context->MapKey(LightAction, EKeys::LeftMouseButton);
	Context->MapKey(LightAction, EKeys::Gamepad_RightShoulder);
	Context->MapKey(HeavyAction, EKeys::F);
	Context->MapKey(HeavyAction, EKeys::Gamepad_RightTrigger);
	Context->MapKey(BlockAction, EKeys::RightMouseButton);
	Context->MapKey(BlockAction, EKeys::Gamepad_LeftShoulder);
	Context->MapKey(DodgeAction, EKeys::SpaceBar);
	Context->MapKey(DodgeAction, EKeys::Gamepad_FaceButton_Right);
	Context->MapKey(EchoHaleAction, EKeys::Q);
	Context->MapKey(EchoHaleAction, EKeys::Gamepad_LeftTrigger);
	Context->MapKey(EchoRunaAction, EKeys::E);
	Context->MapKey(EchoRunaAction, EKeys::Gamepad_DPad_Up);
	Context->MapKey(LockAction, EKeys::Tab);
	Context->MapKey(LockAction, EKeys::MiddleMouseButton);
	Context->MapKey(LockAction, EKeys::Gamepad_RightThumbstick);
}

void AMilPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateInputAssets();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->AddMappingContext(MappingContext, 0);
			}
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogMillennium, Error, TEXT("Eskil needs the Enhanced Input component. Check DefaultInput.ini."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMilPlayerCharacter::OnMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMilPlayerCharacter::OnMoveStopped);
	Input->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AMilPlayerCharacter::OnMoveStopped);
	Input->BindAction(LookMouseAction, ETriggerEvent::Triggered, this, &AMilPlayerCharacter::OnLookMouse);
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &AMilPlayerCharacter::OnLookStick);
	Input->BindAction(LookStickAction, ETriggerEvent::Completed, this, &AMilPlayerCharacter::OnLookStickStopped);
	Input->BindAction(LookStickAction, ETriggerEvent::Canceled, this, &AMilPlayerCharacter::OnLookStickStopped);

	Input->BindAction(LightAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnLightPressed);
	Input->BindAction(HeavyAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnHeavyPressed);
	Input->BindAction(DodgeAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnDodgePressed);
	Input->BindAction(BlockAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnBlockPressed);
	Input->BindAction(BlockAction, ETriggerEvent::Completed, this, &AMilPlayerCharacter::OnBlockReleased);
	Input->BindAction(BlockAction, ETriggerEvent::Canceled, this, &AMilPlayerCharacter::OnBlockReleased);
	Input->BindAction(EchoHaleAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnEchoHalePressed);
	Input->BindAction(EchoRunaAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnEchoRunaPressed);
	Input->BindAction(LockAction, ETriggerEvent::Started, this, &AMilPlayerCharacter::OnLockPressed);
}

void AMilPlayerCharacter::OnMove(const FInputActionValue& Value)
{
	InputMove(Value.Get<FVector2D>());
}

void AMilPlayerCharacter::OnMoveStopped(const FInputActionValue& Value)
{
	InputMove(FVector2D::ZeroVector);
}

void AMilPlayerCharacter::OnLookMouse(const FInputActionValue& Value)
{
	InputLook(Value.Get<FVector2D>() * MouseSensitivity);
}

void AMilPlayerCharacter::OnLookStick(const FInputActionValue& Value)
{
	StickLookAxis = Value.Get<FVector2D>();
}

void AMilPlayerCharacter::OnLookStickStopped(const FInputActionValue& Value)
{
	StickLookAxis = FVector2D::ZeroVector;
}

void AMilPlayerCharacter::OnLightPressed() { PressAbility(MilTags::Ability_Attack_Light); }
void AMilPlayerCharacter::OnHeavyPressed() { PressAbility(MilTags::Ability_Attack_Heavy); }
void AMilPlayerCharacter::OnDodgePressed() { PressAbility(MilTags::Ability_Dodge); }
void AMilPlayerCharacter::OnBlockPressed() { PressAbility(MilTags::Ability_Block); }
void AMilPlayerCharacter::OnBlockReleased() { ReleaseAbility(MilTags::Ability_Block); }
void AMilPlayerCharacter::OnEchoHalePressed() { PressAbility(MilTags::Ability_Echo_Hale); }
void AMilPlayerCharacter::OnEchoRunaPressed() { PressAbility(MilTags::Ability_Echo_Runa); }
void AMilPlayerCharacter::OnLockPressed() { ToggleLockOn(); }
