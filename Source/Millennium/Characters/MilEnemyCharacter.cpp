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
