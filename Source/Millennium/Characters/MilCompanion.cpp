#include "Characters/MilCompanion.h"

#include "Characters/MilPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

// --- Companion ---------------------------------------------------------------

AMilCompanion::AMilCompanion()
{
	Team = EMilTeam::Neutral;
	DisplayName = FText::FromString(TEXT("Maren"));
	BodyMaterialPath = MilAssets::BodyMaren;
	Gear = { { MilAssets::GearMarenHood, TEXT("head") }, { MilAssets::GearMarenCloak, TEXT("spine_05") } };
	MeshPath = MilAssets::EnemyMesh;

	WalkSpeed = 540.f;
	KnockbackSpeed = 0.f;

	AIControllerClass = AMilCompanionController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Nobody is ever blocked by her, and she does not push the camera around.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

// --- Controller --------------------------------------------------------------

AMilCompanionController::AMilCompanionController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = false;
}

void AMilCompanionController::RefreshLeaderAndThreat(AMilCompanion& Self)
{
	AMilCharacterBase* Leader = Self.Leader.Get();
	if (!Leader)
	{
		for (TActorIterator<AMilPlayerCharacter> It(GetWorld()); It; ++It)
		{
			Leader = *It;
			Self.Leader = Leader;
			break;
		}
	}

	Threat.Reset();
	if (!Leader)
	{
		return;
	}

	float NearestDistance = Self.ThreatRange;
	for (TActorIterator<AMilCharacterBase> It(GetWorld()); It; ++It)
	{
		AMilCharacterBase* Candidate = *It;
		if (!Leader->IsHostileTo(Candidate) || Candidate->IsDead())
		{
			continue;
		}
		const float Distance = FVector::Dist2D(Candidate->GetActorLocation(), Leader->GetActorLocation());
		if (Distance <= NearestDistance)
		{
			NearestDistance = Distance;
			Threat = Candidate;
		}
	}
}

void AMilCompanionController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMilCompanion* Self = Cast<AMilCompanion>(GetPawn());
	if (!Self)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextRefreshTime)
	{
		NextRefreshTime = Now + 0.3;
		RefreshLeaderAndThreat(*Self);
	}

	const AMilCharacterBase* Leader = Self->Leader.Get();
	if (!Leader)
	{
		return;
	}

	const FVector SelfLocation = Self->GetActorLocation();
	const FVector LeaderLocation = Leader->GetActorLocation();
	const float LeaderDistance = FVector::Dist2D(SelfLocation, LeaderLocation);

	if (LeaderDistance > Self->CatchUpDistance)
	{
		// Lost him: appear a few steps behind him.
		const FVector Behind = LeaderLocation - Leader->GetActorForwardVector() * 260.f;
		Self->SetActorLocation(FVector(Behind.X, Behind.Y, LeaderLocation.Z), false, nullptr, ETeleportType::TeleportPhysics);
		bMoving = false;
		return;
	}

	FVector Goal = LeaderLocation;
	float StartDistance = Self->FollowStartDistance;
	float StopDistance = Self->FollowStopDistance;

	if (const AMilCharacterBase* Enemy = Threat.Get())
	{
		// A fight: wait on the far side of Eskil, away from the enemy.
		FVector Away = (LeaderLocation - Enemy->GetActorLocation()).GetSafeNormal2D();
		if (Away.IsNearlyZero())
		{
			Away = -Leader->GetActorForwardVector();
		}
		Goal = LeaderLocation + Away * Self->CombatDistance;
		StartDistance = 220.f;
		StopDistance = 90.f;
	}

	const float GoalDistance = FVector::Dist2D(SelfLocation, Goal);
	if (GoalDistance > StartDistance)
	{
		bMoving = true;
	}
	else if (GoalDistance < StopDistance)
	{
		bMoving = false;
	}

	if (bMoving)
	{
		Self->AddMovementInput((Goal - SelfLocation).GetSafeNormal2D(), 1.f);
	}
}
