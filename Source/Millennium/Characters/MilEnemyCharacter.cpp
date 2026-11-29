#include "Characters/MilEnemyCharacter.h"

#include "AI/MilEnemyAIController.h"
#include "Abilities/MilAbility_Defense.h"
#include "Abilities/MilAbility_Boss.h"
#include "Abilities/MilAbility_Melee.h"
#include "AbilitySystemComponent.h"
#include "Characters/MilEchoActor.h"
#include "Game/MilFeedback.h"
#include "Game/MilGameMode.h"
#include "Story/MilDialoguePlayer.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/GameInstance.h"
#include "Game/MilRunState.h"
#include "GameFramework/CharacterMovementComponent.h"

AMilEnemyCharacter::AMilEnemyCharacter()
{
	Team = EMilTeam::Order;
	MeshPath = MilAssets::EnemyMesh;

	AIControllerClass = AMilEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// A broken guard leaves an enemy open long enough for a full light combo.
	GuardBreakStaggerDuration = 1.8f;

	// Enemies keep facing their target instead of turning into their movement.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->bUseControllerDesiredRotation = true;
	Movement->RotationRate = FRotator(0.f, 420.f, 0.f);
}

void AMilEnemyCharacter::FaceAttackDirection()
{
	if (const AMilCharacterBase* Target = CombatTarget.Get())
	{
		FVector Direction = Target->GetActorLocation() - GetActorLocation();
		Direction.Z = 0.f;
		if (!Direction.IsNearlyZero())
		{
			SetActorRotation(Direction.Rotation());
		}
	}
}

void AMilEnemyCharacter::Die(AActor* Killer)
{
	Super::Die(Killer);
	SetLifeSpan(10.f);

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (UMilRunState* RunState = GameInstance->GetSubsystem<UMilRunState>())
		{
			// Quests can wait for a specific enemy type or for any enemy.
			if (!DeathEvent.IsNone())
			{
				RunState->NotifyEvent(DeathEvent);
			}
			RunState->NotifyEvent(TEXT("kill_enemy"));
			if (!DeathFlag.IsNone())
			{
				RunState->SetFlag(DeathFlag);
			}
		}
	}
}

bool AMilEnemyCharacter::ChooseAttack(float Distance, FGameplayTag& OutAttack) const
{
	if (Distance > AttackRange)
	{
		return false;
	}
	OutAttack = FMath::FRand() < HeavyAttackChance ? MilTags::Ability_Attack_Heavy.GetTag() : MilTags::Ability_Attack_Light.GetTag();
	return true;
}

AMilZealot::AMilZealot()
{
	DisplayName = FText::FromString(TEXT("Pilgrim Zealot"));
	DeathEvent = TEXT("kill_zealot");
	BodyMaterialPath = MilAssets::BodyZealot;
	Gear = { { MilAssets::GearHood, TEXT("head") }, { MilAssets::GearMantle, TEXT("spine_05") } };

	StartMaxHealth = 40.f;
	StartMaxStamina = 40.f;
	StartMaxPoise = 15.f;
	WalkSpeed = 430.f;

	AttackRange = 150.f;
	HoldDistance = 380.f;
	HeavyAttackChance = 0.f;
	ComboChance = 0.3f;
	RecoverTimeMin = 0.7f;
	RecoverTimeMax = 1.4f;
	bCanBlock = false;
}

void AMilZealot::GrantStartupAbilities()
{
	GrantAbility(UMilAbility_ZealotAttack::StaticClass(), MilTags::Ability_Attack_Light);
}

AMilWardenOsric::AMilWardenOsric()
{
	DisplayName = FText::FromString(TEXT("Warden Osric"));
	DeathEvent = TEXT("kill_osric");
	bIsBoss = true;
	RightHandMeshPath = MilAssets::SwordMesh;
	LeftHandMeshPath = MilAssets::ShieldMesh;

	DeathFlag = TEXT("osric_defeated");
	BodyMaterialPath = MilAssets::BodyOsric;
	Gear = { { MilAssets::GearGreatHelm, TEXT("head") }, { MilAssets::GearPauldronL, TEXT("upperarm_l") },
		{ MilAssets::GearPauldronR, TEXT("upperarm_r") }, { MilAssets::GearCape, TEXT("spine_05") } };
	StartMaxHealth = 320.f;
	StartMaxStamina = 120.f;
	StartMaxPoise = 70.f;
	WalkSpeed = 340.f;
	// He shakes off a stagger faster than his men, so stuns alone do not beat him.
	StaggerDurationScale = 0.6f;

	// A head taller than his men. The mesh scales around the feet.
	GetMesh()->SetRelativeScale3D(FVector(1.1f));

	AttackRange = 180.f;
	HoldDistance = 400.f;
	HeavyAttackChance = 0.4f;
	ComboChance = 0.75f;
	BlockChance = 0.6f;
	BlockHoldTime = 1.1f;
	RecoverTimeMin = 0.8f;
	RecoverTimeMax = 1.5f;
	bCanBlock = true;
}

void AMilWardenOsric::GrantStartupAbilities()
{
	GrantAbility(UMilAbility_OsricCombo::StaticClass(), MilTags::Ability_Attack_Light);
	GrantAbility(UMilAbility_OsricHeavy::StaticClass(), MilTags::Ability_Attack_Heavy);
	GrantAbility(UMilAbility_Block::StaticClass(), MilTags::Ability_Block);
	GrantAbility(UMilAbility_Slam::StaticClass(), MilTags::Ability_Attack_Slam);
	GrantAbility(UMilAbility_Charge::StaticClass(), MilTags::Ability_Attack_Charge);
}

bool AMilWardenOsric::ChooseAttack(float Distance, FGameplayTag& OutAttack) const
{
	// From the second phase on he closes distance with a charge and punishes
	// standing next to him with a slam.
	if (Phase >= 2)
	{
		if (Distance > 450.f && Distance < 1500.f && GetCooldownRemaining(MilTags::Cooldown_Charge) <= 0.f)
		{
			OutAttack = MilTags::Ability_Attack_Charge.GetTag();
			return true;
		}
		const float SlamChance = Phase >= 3 ? 0.55f : 0.35f;
		if (Distance < 330.f && GetCooldownRemaining(MilTags::Cooldown_Slam) <= 0.f && FMath::FRand() < SlamChance)
		{
			OutAttack = MilTags::Ability_Attack_Slam.GetTag();
			return true;
		}
	}
	return Super::ChooseAttack(Distance, OutAttack);
}

void AMilWardenOsric::OnHitTaken(const FMilHitInfo& Hit, EMilHitResult Result)
{
	Super::OnHitTaken(Hit, Result);
	if (IsDead())
	{
		return;
	}
	const float Share = GetHealth() / FMath::Max(1.f, GetMaxHealth());
	if (Phase < 2 && Share <= PhaseTwoAt)
	{
		EnterPhase(2);
	}
	else if (Phase < 3 && Share <= PhaseThreeAt)
	{
		EnterPhase(3);
	}
}

void AMilWardenOsric::EnterPhase(int32 NewPhase)
{
	Phase = NewPhase;
	AbilitySystem->CancelAllAbilities();
	EndStagger();
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Invulnerable, 1);
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Staggered, 1);
	GetWorldTimerManager().SetTimer(RoarTimer, this, &AMilWardenOsric::EndRoar, 1.6f, false);

	AMilEchoPulse::Spawn(GetWorld(), GetActorLocation() - FVector(0.f, 0.f, 92.f), 700.f, 0.7f, FLinearColor(1.f, 0.18f, 0.06f), 500.f);
	if (UMilFeedback* Feedback = UMilFeedback::Get(this))
	{
		Feedback->AddFloatingText(GetActorLocation() + FVector(0.f, 0.f, 120.f), NewPhase == 2 ? TEXT("THE WARDEN RALLIES") : TEXT("THE WARDEN RAGES"), FLinearColor(1.f, 0.35f, 0.2f), 1.8f);
	}
	if (UMilDialoguePlayer* Dialogue = GetWorld()->GetSubsystem<UMilDialoguePlayer>())
	{
		Dialogue->StartDialogue(NewPhase == 2 ? TEXT("r1_osric_phase2") : TEXT("r1_osric_phase3"));
	}

	if (NewPhase == 2)
	{
		// He calls the zealots of the keep to his side.
		if (AMilGameMode* GameMode = GetWorld()->GetAuthGameMode<AMilGameMode>())
		{
			GameMode->SpawnEncounter(TEXT("osric_adds"));
		}
		RecoverTimeMin = 0.6f;
		RecoverTimeMax = 1.2f;
		StaggerDurationScale = 0.5f;
	}
	else
	{
		WalkSpeed = 430.f;
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		ComboChance = 0.95f;
		HeavyAttackChance = 0.5f;
		BlockChance = 0.35f;
		RecoverTimeMin = 0.4f;
		RecoverTimeMax = 0.9f;
		StaggerDurationScale = 0.4f;
	}
}

void AMilWardenOsric::EndRoar()
{
	AbilitySystem->SetLooseGameplayTagCount(MilTags::State_Invulnerable, 0);
	EndStagger();
}

AMilFootman::AMilFootman()
{
	DisplayName = FText::FromString(TEXT("Footman"));
	DeathEvent = TEXT("kill_footman");
	BodyMaterialPath = MilAssets::BodyFootman;
	Gear = { { MilAssets::GearHelm, TEXT("head") }, { MilAssets::GearTabard, TEXT("spine_05") } };
	RightHandMeshPath = MilAssets::SwordMesh;
	LeftHandMeshPath = MilAssets::ShieldMesh;

	StartMaxHealth = 85.f;
	StartMaxStamina = 60.f;
	StartMaxPoise = 35.f;
	WalkSpeed = 360.f;

	bCanBlock = true;
}

void AMilFootman::GrantStartupAbilities()
{
	GrantAbility(UMilAbility_FootmanLight::StaticClass(), MilTags::Ability_Attack_Light);
	GrantAbility(UMilAbility_FootmanHeavy::StaticClass(), MilTags::Ability_Attack_Heavy);
	GrantAbility(UMilAbility_Block::StaticClass(), MilTags::Ability_Block);
}
