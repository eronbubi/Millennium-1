#include "Characters/MilEnemyCharacter.h"

#include "AI/MilEnemyAIController.h"
#include "Abilities/MilAbility_Defense.h"
#include "Abilities/MilAbility_Melee.h"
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
		}
	}
}

AMilZealot::AMilZealot()
{
	DisplayName = FText::FromString(TEXT("Pilgrim Zealot"));
	DeathEvent = TEXT("kill_zealot");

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

	StartMaxHealth = 260.f;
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
}

AMilFootman::AMilFootman()
{
	DisplayName = FText::FromString(TEXT("Footman"));
	DeathEvent = TEXT("kill_footman");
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
