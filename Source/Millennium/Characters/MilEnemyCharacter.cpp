#include "Characters/MilEnemyCharacter.h"

#include "AI/MilEnemyAIController.h"
#include "Abilities/MilAbility_Defense.h"
#include "Abilities/MilAbility_Melee.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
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
}

AMilFootman::AMilFootman()
{
	DisplayName = FText::FromString(TEXT("Footman"));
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
