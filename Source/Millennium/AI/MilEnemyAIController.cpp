#include "AI/MilEnemyAIController.h"

#include "AI/MilCombatDirector.h"
#include "Abilities/MilAbility_Melee.h"
#include "Abilities/MilGameplayAbility.h"
#include "Characters/MilEnemyCharacter.h"
#include "Core/MilGameplayTags.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Story/MilDialoguePlayer.h"

AMilEnemyAIController::AMilEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = false;
}

void AMilEnemyAIController::OnUnPossess()
{
	if (AMilEnemyCharacter* Self = Cast<AMilEnemyCharacter>(GetPawn()))
	{
		ReleaseToken(*Self);
	}
	Super::OnUnPossess();
}

UMilCombatDirector* AMilEnemyAIController::GetDirector() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UMilCombatDirector>() : nullptr;
}

void AMilEnemyAIController::ReleaseToken(AMilEnemyCharacter& Self)
{
	if (UMilCombatDirector* Director = GetDirector())
	{
		Director->ReleaseToken(&Self);
	}
}

void AMilEnemyAIController::SetState(EMilAIState NewState)
{
	State = NewState;
	StateTime = 0.f;
}

AMilCharacterBase* AMilEnemyAIController::FindTarget(const AMilEnemyCharacter& Self)
{
	const double Now = GetWorld()->GetTimeSeconds();

	AMilCharacterBase* Target = CachedTarget.Get();
	const bool bTargetUsable = Target && !Target->IsDead()
		&& FVector::Dist2D(Target->GetActorLocation(), Self.GetActorLocation()) <= Self.AggroRange * 1.3f;

	if (bTargetUsable && Now < NextTargetSearchTime)
	{
		return Target;
	}

	NextTargetSearchTime = Now + 0.3;

	AMilCharacterBase* Nearest = nullptr;
	float NearestDistance = Self.AggroRange;
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		AMilCharacterBase* Candidate = *It;
		if (!Self.IsHostileTo(Candidate) || Candidate->IsDead())
		{
			continue;
		}
		const float Distance = FVector::Dist2D(Candidate->GetActorLocation(), Self.GetActorLocation());
		if (Distance <= NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Candidate;
		}
	}

	// Keep a target that is still in the wider leash range if nothing closer was found.
	CachedTarget = Nearest ? Nearest : (bTargetUsable ? Target : nullptr);
	return CachedTarget.Get();
}

void AMilEnemyAIController::StartAttack(AMilEnemyCharacter& Self)
{
	const bool bHeavy = FMath::FRand() < Self.HeavyAttackChance;
	CurrentAttackTag = bHeavy ? MilTags::Ability_Attack_Heavy.GetTag() : MilTags::Ability_Attack_Light.GetTag();

	if (!Self.TryActivateAbilityByTag(CurrentAttackTag))
	{
		ReleaseToken(Self);
		SetState(EMilAIState::Recover);
		StateDuration = 0.4f;
		return;
	}

	SetState(EMilAIState::Attack);
	LastSeenAttackStep = 0;

	if (!bHeavy && FMath::FRand() < Self.ComboChance)
	{
		if (UMilGameplayAbility* Attack = Self.GetActiveAbility(CurrentAttackTag))
		{
			Attack->InputPressedWhileActive();
		}
	}
}

bool AMilEnemyAIController::TryBlockReaction(AMilEnemyCharacter& Self, const AMilCharacterBase& Target, float Distance)
{
	if (!Self.bCanBlock || bReactedToAttack || Distance > 280.f)
	{
		return false;
	}
	if (!Target.HasStateTag(MilTags::State_Attacking) || !Target.IsInFront(&Self, 0.3f))
	{
		return false;
	}

	// One roll per attack of the target.
	bReactedToAttack = true;
	if (FMath::FRand() >= Self.BlockChance)
	{
		return false;
	}
	if (!Self.TryActivateAbilityByTag(MilTags::Ability_Block))
	{
		return false;
	}

	ReleaseToken(Self);
	SetState(EMilAIState::Guard);
	StateDuration = Self.BlockHoldTime;
	return true;
}

void AMilEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMilEnemyCharacter* Self = Cast<AMilEnemyCharacter>(GetPawn());
	if (!Self)
	{
		return;
	}

	if (Self->IsDead())
	{
		ReleaseToken(*Self);
		ClearFocus(EAIFocusPriority::Gameplay);
		return;
	}

	StateTime += DeltaSeconds;

	// Swings do not track the target; an attack is aimed when it starts.
	Self->GetCharacterMovement()->RotationRate.Yaw = Self->HasStateTag(MilTags::State_Attacking) ? 45.f : 420.f;

	if (Self->IsStaggered())
	{
		ReleaseToken(*Self);
		SetState(EMilAIState::Recover);
		StateDuration = 0.35f;
		return;
	}

	AMilCharacterBase* Target = FindTarget(*Self);
	Self->CombatTarget = Target;

	if (!Target)
	{
		ReleaseToken(*Self);
		ClearFocus(EAIFocusPriority::Gameplay);
		if (State != EMilAIState::Idle)
		{
			SetState(EMilAIState::Idle);
		}
		return;
	}

	SetFocus(Target);

	const double Now = GetWorld()->GetTimeSeconds();
	const FVector ToTarget = Target->GetActorLocation() - Self->GetActorLocation();
	const float Distance = ToTarget.Size2D();
	const FVector Direction = ToTarget.GetSafeNormal2D();
	const FVector Sideways = FVector::CrossProduct(FVector::UpVector, Direction);

	if (!Target->HasStateTag(MilTags::State_Attacking))
	{
		bReactedToAttack = false;
	}

	switch (State)
	{
	case EMilAIState::Idle:
		if (FirstTargetTime < 0.0)
		{
			FirstTargetTime = Now;
		}
		// A boss lets the opening words finish, unless he is attacked first.
		if (Self->bIsBoss && Now - FirstTargetTime < 30.0 && Self->GetHealth() >= Self->GetMaxHealth())
		{
			const UMilDialoguePlayer* Dialogue = GetWorld()->GetSubsystem<UMilDialoguePlayer>();
			if (Dialogue && Dialogue->IsPlaying())
			{
				break;
			}
		}
		SetState(EMilAIState::Approach);
		break;

	case EMilAIState::Approach:
		if (Distance > Self->HoldDistance)
		{
			Self->AddMovementInput(Direction, 1.f);
		}
		else
		{
			SetState(EMilAIState::Hold);
		}
		break;

	case EMilAIState::Hold:
		if (TryBlockReaction(*Self, *Target, Distance))
		{
			break;
		}

		if (Distance > Self->HoldDistance + 90.f)
		{
			Self->AddMovementInput(Direction, 0.8f);
		}
		else if (Distance < Self->HoldDistance - 130.f)
		{
			Self->AddMovementInput(-Direction, 0.7f);
		}

		if (Now >= NextStrafeFlipTime)
		{
			StrafeSign = FMath::RandBool() ? 1.f : -1.f;
			NextStrafeFlipTime = Now + FMath::FRandRange(1.8, 4.0);
		}
		Self->AddMovementInput(Sideways * StrafeSign, 0.5f);

		if (Now >= NextTokenRequestTime)
		{
			NextTokenRequestTime = Now + FMath::FRandRange(0.35, 0.8);
			UMilCombatDirector* Director = GetDirector();
			if (!Director || Director->RequestToken(Self))
			{
				SetState(EMilAIState::Close);
			}
		}
		break;

	case EMilAIState::Close:
		if (Distance > Self->AttackRange)
		{
			Self->AddMovementInput(Direction, 1.f);
			if (StateTime > 4.f)
			{
				// The target keeps running away: give someone else the turn.
				ReleaseToken(*Self);
				SetState(EMilAIState::Hold);
			}
		}
		else
		{
			StartAttack(*Self);
		}
		break;

	case EMilAIState::Attack:
		if (!Self->IsAbilityActive(CurrentAttackTag))
		{
			ReleaseToken(*Self);
			SetState(EMilAIState::Recover);
			StateDuration = FMath::FRandRange(Self->RecoverTimeMin, Self->RecoverTimeMax);
		}
		else if (const UMilAbility_Melee* Attack = Cast<UMilAbility_Melee>(Self->GetActiveAbility(CurrentAttackTag)))
		{
			// Each new swing of a combo gets its own roll for a follow-up.
			if (Attack->GetCurrentStep() > LastSeenAttackStep)
			{
				LastSeenAttackStep = Attack->GetCurrentStep();
				if (FMath::FRand() < Self->ComboChance)
				{
					Self->GetActiveAbility(CurrentAttackTag)->InputPressedWhileActive();
				}
			}
		}
		break;

	case EMilAIState::Recover:
		if (TryBlockReaction(*Self, *Target, Distance))
		{
			break;
		}
		if (Distance < Self->HoldDistance - 60.f)
		{
			Self->AddMovementInput(-Direction, 0.45f);
		}
		if (StateTime >= StateDuration)
		{
			SetState(Distance > Self->HoldDistance ? EMilAIState::Approach : EMilAIState::Hold);
		}
		break;

	case EMilAIState::Guard:
		if (StateTime >= StateDuration || !Self->IsAbilityActive(MilTags::Ability_Block))
		{
			if (UMilGameplayAbility* Guard = Self->GetActiveAbility(MilTags::Ability_Block))
			{
				Guard->InputReleasedWhileActive();
			}
			SetState(EMilAIState::Hold);
		}
		break;
	}
}
