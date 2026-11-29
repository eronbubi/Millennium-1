#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AI/MilCombatDirector.h"
#include "Abilities/MilAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Characters/MilCompanion.h"
#include "Characters/MilEnemyCharacter.h"
#include "Characters/MilPlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Core/MilGameplayTags.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/WorldSettings.h"

#define MIL_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	/**
	 * A small game world with a floor, torn down when the test ends.
	 * Time only advances through Advance(), so every test is deterministic
	 * apart from the random choices of the enemy AI.
	 */
	struct FMilTestWorld
	{
		UWorld* World = nullptr;

		FMilTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("MilTestWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();

			// Without a game mode nobody tells the world that play has begun,
			// and spawned actors would never receive BeginPlay.
			if (AWorldSettings* Settings = World->GetWorldSettings())
			{
				Settings->NotifyBeginPlay();
				Settings->NotifyMatchStarted();
			}

			AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
			UStaticMeshComponent* FloorMesh = Floor->GetStaticMeshComponent();
			FloorMesh->SetMobility(EComponentMobility::Movable);
			FloorMesh->SetStaticMesh(MilAssets::Load<UStaticMesh>(MilAssets::ShapeCube));
			Floor->SetActorScale3D(FVector(200.f, 200.f, 1.f));
		}

		~FMilTestWorld()
		{
			World->EndPlay(EEndPlayReason::Quit);
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Advance(float Seconds)
		{
			const float Step = 1.f / 60.f;
			for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
			{
				World->Tick(LEVELTICK_All, Step);
				++GFrameCounter;
			}
		}

		AMilPlayerCharacter* SpawnPlayer(const FVector& Location, float Yaw = 0.f)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AMilPlayerCharacter* Player = World->SpawnActor<AMilPlayerCharacter>(Location, FRotator(0.f, Yaw, 0.f), Params);
			if (Player)
			{
				// Eskil has no controller in tests; let his movement run anyway.
				Player->GetCharacterMovement()->bRunPhysicsWithNoController = true;
				Player->GetCharacterMovement()->SetDefaultMovementMode();
			}
			return Player;
		}

		AMilFootman* SpawnFootman(const FVector& Location, float Yaw, bool bWithAI)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AMilFootman* Footman = World->SpawnActor<AMilFootman>(Location, FRotator(0.f, Yaw, 0.f), Params);
			if (Footman && !bWithAI)
			{
				if (AController* Controller = Footman->GetController())
				{
					Controller->UnPossess();
					Controller->Destroy();
				}
				// Pushes and knockback still have to move him.
				Footman->GetCharacterMovement()->bRunPhysicsWithNoController = true;
				Footman->GetCharacterMovement()->SetDefaultMovementMode();
			}
			return Footman;
		}
	};

	/** Eskil at the origin and a passive footman right in front of him, facing each other. */
	struct FMilDuel : FMilTestWorld
	{
		AMilPlayerCharacter* Eskil = nullptr;
		AMilFootman* Footman = nullptr;

		FMilDuel()
		{
			Eskil = SpawnPlayer(FVector(0.f, 0.f, 100.f));
			Footman = SpawnFootman(FVector(130.f, 0.f, 100.f), 180.f, false);
			Advance(0.3f);
		}

		bool IsValid() const { return Eskil && Footman; }

		EMilHitResult FootmanHitsEskil(float Damage, float PoiseDamage = 0.f) const
		{
			FMilHitInfo Hit;
			Hit.Attacker = Footman;
			Hit.Damage = Damage;
			Hit.PoiseDamage = PoiseDamage;
			return Eskil->ReceiveHit(Hit);
		}

		EMilHitResult EskilHitsFootman(float Damage, float PoiseDamage = 0.f) const
		{
			FMilHitInfo Hit;
			Hit.Attacker = Eskil;
			Hit.Damage = Damage;
			Hit.PoiseDamage = PoiseDamage;
			return Footman->ReceiveHit(Hit);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilDamageTest, "Millennium.Combat.Damage", MIL_TEST_FLAGS)
bool FMilDamageTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	TestEqual(TEXT("Eskil starts with full health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);
	TestTrue(TEXT("Eskil and the footman are hostile"), Duel.Eskil->IsHostileTo(Duel.Footman));

	TestTrue(TEXT("unguarded hit deals damage"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Damaged);
	TestEqual(TEXT("health after a hit of 20"), Duel.Eskil->GetHealth(), 80.f, 0.01f);
	TestFalse(TEXT("still alive"), Duel.Eskil->IsDead());

	TestTrue(TEXT("lethal hit kills"), Duel.FootmanHitsEskil(500.f) == EMilHitResult::Killed);
	TestTrue(TEXT("dead after a lethal hit"), Duel.Eskil->IsDead());
	TestEqual(TEXT("health does not go below zero"), Duel.Eskil->GetHealth(), 0.f, 0.01f);
	TestTrue(TEXT("a dead character is not hit again"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Evaded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilBlockTest, "Millennium.Combat.Block", MIL_TEST_FLAGS)
bool FMilBlockTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	Duel.Eskil->PressAbility(MilTags::Ability_Block);
	TestTrue(TEXT("guard is up"), Duel.Eskil->HasStateTag(MilTags::State_Blocking));

	TestTrue(TEXT("frontal hit is blocked"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Blocked);
	TestEqual(TEXT("blocked hit costs no health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);
	TestEqual(TEXT("blocked hit costs stamina"), Duel.Eskil->GetStamina(), 76.f, 0.01f);

	// Turn Eskil around: the guard only protects the front.
	Duel.Eskil->SetActorRotation(FRotator(0.f, 180.f, 0.f));
	TestTrue(TEXT("hit from behind goes through the guard"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Damaged);
	TestEqual(TEXT("health after the hit from behind"), Duel.Eskil->GetHealth(), 80.f, 0.01f);

	Duel.Eskil->ReleaseAbility(MilTags::Ability_Block);
	TestFalse(TEXT("guard is down after release"), Duel.Eskil->HasStateTag(MilTags::State_Blocking));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilGuardBreakTest, "Millennium.Combat.GuardBreak", MIL_TEST_FLAGS)
bool FMilGuardBreakTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	Duel.Eskil->GetAbilitySystemComponent()->SetNumericAttributeBase(UMilAttributeSet::GetStaminaAttribute(), 5.f);
	Duel.Eskil->PressAbility(MilTags::Ability_Block);

	TestTrue(TEXT("hit breaks the guard when stamina is too low"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::GuardBroken);
	TestEqual(TEXT("half of the damage gets through"), Duel.Eskil->GetHealth(), 90.f, 0.01f);
	TestEqual(TEXT("stamina is empty"), Duel.Eskil->GetStamina(), 0.f, 0.01f);
	TestTrue(TEXT("Eskil staggers"), Duel.Eskil->IsStaggered());
	TestFalse(TEXT("guard is down"), Duel.Eskil->HasStateTag(MilTags::State_Blocking));

	Duel.Eskil->ReleaseAbility(MilTags::Ability_Block);
	Duel.Advance(1.6f);
	TestFalse(TEXT("stagger ends"), Duel.Eskil->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilDodgeTest, "Millennium.Combat.Dodge", MIL_TEST_FLAGS)
bool FMilDodgeTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	const FVector Start = Duel.Eskil->GetActorLocation();
	Duel.Eskil->PressAbility(MilTags::Ability_Dodge);
	TestTrue(TEXT("dodge started"), Duel.Eskil->HasStateTag(MilTags::State_Dodging));
	TestEqual(TEXT("dodge costs stamina"), Duel.Eskil->GetStamina(), 78.f, 0.01f);

	TestTrue(TEXT("hit at the start of the dodge is evaded"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Evaded);
	TestEqual(TEXT("evaded hit costs no health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);

	Duel.Advance(0.4f);
	TestTrue(TEXT("hit after the invulnerable window connects"), Duel.FootmanHitsEskil(20.f) == EMilHitResult::Damaged);

	Duel.Advance(0.3f);
	TestFalse(TEXT("dodge is over"), Duel.Eskil->HasStateTag(MilTags::State_Dodging));

	const float Travelled = FVector::Dist2D(Start, Duel.Eskil->GetActorLocation());
	TestTrue(FString::Printf(TEXT("dodge moved Eskil (travelled %.0f cm)"), Travelled), Travelled > 200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilPoiseTest, "Millennium.Combat.Poise", MIL_TEST_FLAGS)
bool FMilPoiseTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	// The footman has 35 poise.
	Duel.EskilHitsFootman(5.f, 20.f);
	TestFalse(TEXT("one light hit does not stagger"), Duel.Footman->IsStaggered());
	TestEqual(TEXT("poise after the first hit"), Duel.Footman->GetPoise(), 15.f, 0.01f);

	Duel.EskilHitsFootman(5.f, 20.f);
	TestTrue(TEXT("poise break staggers"), Duel.Footman->IsStaggered());
	TestEqual(TEXT("poise is restored after the break"), Duel.Footman->GetPoise(), 35.f, 0.01f);

	Duel.Advance(1.2f);
	TestFalse(TEXT("stagger ends"), Duel.Footman->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilLightAttackTest, "Millennium.Combat.LightAttack", MIL_TEST_FLAGS)
bool FMilLightAttackTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	Duel.Eskil->PressAbility(MilTags::Ability_Attack_Light);
	TestTrue(TEXT("attack started"), Duel.Eskil->IsAbilityActive(MilTags::Ability_Attack_Light));
	TestTrue(TEXT("attack is committed"), Duel.Eskil->HasStateTag(MilTags::State_Attacking));
	TestEqual(TEXT("first swing costs stamina"), Duel.Eskil->GetStamina(), 89.f, 0.01f);

	Duel.Advance(4.f);
	TestFalse(TEXT("attack ended"), Duel.Eskil->IsAbilityActive(MilTags::Ability_Attack_Light));
	TestEqual(TEXT("one swing hit the footman once"), Duel.Footman->GetHealth(), 67.f, 0.01f);

	// Second press during the swing queues the next swing.
	Duel.Eskil->PressAbility(MilTags::Ability_Attack_Light);
	Duel.Advance(0.05f);
	Duel.Eskil->PressAbility(MilTags::Ability_Attack_Light);
	Duel.Advance(6.f);
	TestEqual(TEXT("two swings hit the footman twice"), Duel.Footman->GetHealth(), 31.f, 0.01f);
	TestFalse(TEXT("combo ended"), Duel.Eskil->IsAbilityActive(MilTags::Ability_Attack_Light));
	TestFalse(TEXT("no attack state left behind"), Duel.Eskil->HasStateTag(MilTags::State_Attacking));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilStaminaTest, "Millennium.Combat.Stamina", MIL_TEST_FLAGS)
bool FMilStaminaTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	Duel.Eskil->ConsumeStamina(60.f);
	TestEqual(TEXT("stamina after use"), Duel.Eskil->GetStamina(), 40.f, 0.01f);

	Duel.Advance(0.5f);
	TestEqual(TEXT("no regeneration during the delay"), Duel.Eskil->GetStamina(), 40.f, 0.01f);

	Duel.Advance(6.f);
	TestEqual(TEXT("stamina regenerates to full"), Duel.Eskil->GetStamina(), 100.f, 0.01f);

	Duel.Eskil->GetAbilitySystemComponent()->SetNumericAttributeBase(UMilAttributeSet::GetStaminaAttribute(), 0.f);
	TestFalse(TEXT("no dodge with empty stamina"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Dodge));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilEchoHaleTest, "Millennium.Echo.Hale", MIL_TEST_FLAGS)
bool FMilEchoHaleTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	const FVector FootmanStart = Duel.Footman->GetActorLocation();
	Duel.Eskil->PressAbility(MilTags::Ability_Echo_Hale);
	TestTrue(TEXT("shield is up"), Duel.Eskil->HasStateTag(MilTags::State_Shieldwall));

	// The bash: the footman in front is hurt a little, staggers and is thrown back.
	TestEqual(TEXT("the bash hurts the footman a little"), Duel.Footman->GetHealth(), 75.f, 0.01f);
	TestTrue(TEXT("the bash staggers the footman"), Duel.Footman->IsStaggered());

	TestTrue(TEXT("hit in the perfect window is a perfect block"), Duel.FootmanHitsEskil(30.f) == EMilHitResult::PerfectBlocked);
	TestEqual(TEXT("perfect block costs no health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);
	TestEqual(TEXT("perfect block costs no stamina"), Duel.Eskil->GetStamina(), 100.f, 0.01f);

	Duel.Advance(0.5f);
	const float Pushed = static_cast<float>(FVector::Dist2D(FootmanStart, Duel.Footman->GetActorLocation()));
	TestTrue(FString::Printf(TEXT("the bash throws the footman back (%.0f cm)"), Pushed), Pushed > 40.f);
	TestTrue(TEXT("later hit is a normal block"), Duel.FootmanHitsEskil(30.f) == EMilHitResult::Blocked);
	TestEqual(TEXT("normal shield block costs no health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);

	Duel.Advance(0.9f);
	TestFalse(TEXT("shield is gone after its duration"), Duel.Eskil->HasStateTag(MilTags::State_Shieldwall));
	TestTrue(TEXT("hit after the shield connects"), Duel.FootmanHitsEskil(30.f) == EMilHitResult::Damaged);

	const float Remaining = Duel.Eskil->GetCooldownRemaining(MilTags::Cooldown_Echo_Hale);
	TestTrue(FString::Printf(TEXT("cooldown is running (%.2f s left)"), Remaining), Remaining > 6.f && Remaining < 7.f);
	TestFalse(TEXT("cannot be used during the cooldown"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Hale));

	Duel.Advance(7.f);
	TestEqual(TEXT("cooldown is over"), Duel.Eskil->GetCooldownRemaining(MilTags::Cooldown_Echo_Hale), 0.f, 0.01f);
	TestTrue(TEXT("can be used again"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Hale));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilEchoHaleBreaksGuardTest, "Millennium.Echo.HaleBreaksGuard", MIL_TEST_FLAGS)
bool FMilEchoHaleBreaksGuardTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	TestTrue(TEXT("the footman raises his shield"), Duel.Footman->TryActivateAbilityByTag(MilTags::Ability_Block));
	TestTrue(TEXT("a light hit is blocked"), Duel.EskilHitsFootman(18.f) == EMilHitResult::Blocked);
	TestEqual(TEXT("the blocked hit costs the footman no health"), Duel.Footman->GetHealth(), 85.f, 0.01f);

	Duel.Eskil->PressAbility(MilTags::Ability_Echo_Hale);
	TestFalse(TEXT("Hale's bash knocks the shield aside"), Duel.Footman->HasStateTag(MilTags::State_Blocking));
	TestTrue(TEXT("the footman staggers"), Duel.Footman->IsStaggered());
	TestEqual(TEXT("half of the bash damage gets through the guard"), Duel.Footman->GetHealth(), 80.f, 0.01f);

	// While he staggers, the sword gets through.
	TestTrue(TEXT("a hit during the stagger connects"), Duel.EskilHitsFootman(18.f) == EMilHitResult::Damaged);

	Duel.Advance(1.2f);
	TestTrue(TEXT("the stagger lasts long enough for a combo"), Duel.Footman->IsStaggered());
	Duel.Advance(1.0f);
	TestFalse(TEXT("the stagger ends"), Duel.Footman->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilHeavyBreaksGuardTest, "Millennium.Combat.HeavyBreaksGuard", MIL_TEST_FLAGS)
bool FMilHeavyBreaksGuardTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	TestTrue(TEXT("the footman raises his shield"), Duel.Footman->TryActivateAbilityByTag(MilTags::Ability_Block));

	// A full guard stops the light combo...
	Duel.Eskil->PressAbility(MilTags::Ability_Attack_Light);
	Duel.Advance(4.f);
	TestEqual(TEXT("the light swing is blocked"), Duel.Footman->GetHealth(), 85.f, 0.01f);
	TestTrue(TEXT("the guard is still up"), Duel.Footman->HasStateTag(MilTags::State_Blocking));

	// ...but not the heavy swing. Stop at the moment it lands.
	Duel.Eskil->PressAbility(MilTags::Ability_Attack_Heavy);
	for (int32 Step = 0; Step < 100 && Duel.Footman->GetHealth() > 84.f; ++Step)
	{
		Duel.Advance(0.05f);
	}
	TestEqual(TEXT("the heavy swing breaks the guard for half damage"), Duel.Footman->GetHealth(), 65.f, 0.01f);
	TestFalse(TEXT("the guard is down"), Duel.Footman->HasStateTag(MilTags::State_Blocking));
	TestTrue(TEXT("the footman staggers"), Duel.Footman->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilEchoRunaTest, "Millennium.Echo.Runa", MIL_TEST_FLAGS)
bool FMilEchoRunaTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	Duel.Eskil->GetAbilitySystemComponent()->SetNumericAttributeBase(UMilAttributeSet::GetHealthAttribute(), 40.f);
	Duel.Eskil->PressAbility(MilTags::Ability_Echo_Runa);
	TestTrue(TEXT("healing is active"), Duel.Eskil->HasStateTag(MilTags::Effect_Mend));

	// A good part arrives at once, so the health bar visibly jumps.
	const float AtOnce = Duel.Eskil->GetHealth();
	TestTrue(FString::Printf(TEXT("a part of the healing arrives at once (%.1f)"), AtOnce), AtOnce > 64.f && AtOnce < 72.f);

	Duel.Advance(2.f);
	const float Halfway = Duel.Eskil->GetHealth();
	TestTrue(FString::Printf(TEXT("more follows over time (%.1f)"), Halfway), Halfway > 78.f && Halfway < 90.f);

	Duel.Advance(3.f);
	const float Healed = Duel.Eskil->GetHealth();
	TestTrue(FString::Printf(TEXT("60 health restored in total (%.1f)"), Healed), Healed > 95.5f && Healed <= 100.f);
	TestFalse(TEXT("healing has ended"), Duel.Eskil->HasStateTag(MilTags::Effect_Mend));

	const float Remaining = Duel.Eskil->GetCooldownRemaining(MilTags::Cooldown_Echo_Runa);
	TestTrue(FString::Printf(TEXT("cooldown is running (%.2f s left)"), Remaining), Remaining > 14.f && Remaining < 16.f);

	// Healing never goes above the maximum.
	Duel.Eskil->GetAbilitySystemComponent()->SetNumericAttributeBase(UMilAttributeSet::GetHealthAttribute(), 95.f);
	Duel.Advance(16.f);
	Duel.Eskil->PressAbility(MilTags::Ability_Echo_Runa);
	Duel.Advance(5.f);
	TestEqual(TEXT("healing stops at full health"), Duel.Eskil->GetHealth(), 100.f, 0.01f);

	// Without a wound she is not called and the cooldown is not spent.
	Duel.Advance(20.f);
	TestFalse(TEXT("Runa is not called at full health"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Runa));
	TestEqual(TEXT("no cooldown was spent"), Duel.Eskil->GetCooldownRemaining(MilTags::Cooldown_Echo_Runa), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilEchoSuppressedTest, "Millennium.Echo.Suppressed", MIL_TEST_FLAGS)
bool FMilEchoSuppressedTest::RunTest(const FString& Parameters)
{
	FMilDuel Duel;
	if (!TestTrue(TEXT("characters spawned"), Duel.IsValid()))
	{
		return false;
	}

	UAbilitySystemComponent* System = Duel.Eskil->GetAbilitySystemComponent();
	System->SetLooseGameplayTagCount(MilTags::State_EchoSuppressed, 1);
	TestFalse(TEXT("Hale cannot be called while echoes are suppressed"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Hale));
	TestFalse(TEXT("Runa cannot be called while echoes are suppressed"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Runa));
	TestTrue(TEXT("the sword still works"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Attack_Light));

	System->SetLooseGameplayTagCount(MilTags::State_EchoSuppressed, 0);
	TestTrue(TEXT("Hale works again"), Duel.Eskil->TryActivateAbilityByTag(MilTags::Ability_Echo_Hale));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilAttackTokenTest, "Millennium.AI.AttackTokens", MIL_TEST_FLAGS)
bool FMilAttackTokenTest::RunTest(const FString& Parameters)
{
	FMilTestWorld Test;
	UMilCombatDirector* Director = Test.World->GetSubsystem<UMilCombatDirector>();
	if (!TestNotNull(TEXT("combat director exists"), Director))
	{
		return false;
	}

	AMilFootman* First = Test.SpawnFootman(FVector(0.f, 0.f, 100.f), 0.f, false);
	AMilFootman* Second = Test.SpawnFootman(FVector(0.f, 300.f, 100.f), 0.f, false);
	AMilFootman* Third = Test.SpawnFootman(FVector(0.f, 600.f, 100.f), 0.f, false);

	Director->MaxTokens = 2;
	TestTrue(TEXT("first attacker gets a token"), Director->RequestToken(First));
	TestTrue(TEXT("second attacker gets a token"), Director->RequestToken(Second));
	TestFalse(TEXT("third attacker has to wait"), Director->RequestToken(Third));
	TestTrue(TEXT("asking again keeps the token"), Director->RequestToken(First));
	TestEqual(TEXT("two tokens are out"), Director->GetActiveTokenCount(), 2);

	Director->ReleaseToken(First);
	TestTrue(TEXT("third attacker gets the freed token"), Director->RequestToken(Third));
	TestFalse(TEXT("first attacker no longer holds one"), Director->HasToken(First));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilFootmanAITest, "Millennium.AI.FootmanAttacks", MIL_TEST_FLAGS)
bool FMilFootmanAITest::RunTest(const FString& Parameters)
{
	FMilTestWorld Test;
	AMilPlayerCharacter* Eskil = Test.SpawnPlayer(FVector(0.f, 0.f, 100.f));
	AMilFootman* Footman = Test.SpawnFootman(FVector(900.f, 0.f, 100.f), 180.f, true);
	if (!TestTrue(TEXT("characters spawned"), Eskil && Footman))
	{
		return false;
	}
	TestNotNull(TEXT("footman has an AI controller"), Footman->GetController());

	const float StartDistance = FVector::Dist2D(Eskil->GetActorLocation(), Footman->GetActorLocation());

	// Eskil stands still. The footman has to walk up and hit him.
	float TimeToFirstHit = -1.f;
	for (int32 Step = 0; Step < 80 && TimeToFirstHit < 0.f; ++Step)
	{
		Test.Advance(0.25f);
		if (Eskil->GetHealth() < 100.f)
		{
			TimeToFirstHit = (Step + 1) * 0.25f;
		}
	}

	const float EndDistance = FVector::Dist2D(Eskil->GetActorLocation(), Footman->GetActorLocation());
	TestTrue(FString::Printf(TEXT("footman closed in (from %.0f to %.0f cm)"), StartDistance, EndDistance), EndDistance < 450.f);
	TestTrue(FString::Printf(TEXT("footman hit Eskil (first hit after %.2f s)"), TimeToFirstHit), TimeToFirstHit > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilZealotTest, "Millennium.AI.Zealot", MIL_TEST_FLAGS)
bool FMilZealotTest::RunTest(const FString& Parameters)
{
	FMilTestWorld Test;
	AMilPlayerCharacter* Eskil = Test.SpawnPlayer(FVector(0.f, 0.f, 100.f));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMilZealot* Zealot = Test.World->SpawnActor<AMilZealot>(FVector(700.f, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), Params);
	if (!TestTrue(TEXT("characters spawned"), Eskil && Zealot))
	{
		return false;
	}

	Test.Advance(0.1f);
	TestEqual(TEXT("a zealot has little health"), Zealot->GetHealth(), 40.f, 0.01f);
	TestFalse(TEXT("a zealot cannot block"), Zealot->bCanBlock);

	// He runs up and hits with bare hands.
	float Lost = 0.f;
	for (int32 Step = 0; Step < 80 && Lost <= 0.f; ++Step)
	{
		Test.Advance(0.25f);
		Lost = 100.f - Eskil->GetHealth();
	}
	TestTrue(FString::Printf(TEXT("the zealot hit Eskil with weak blows (lost %.0f health)"), Lost), Lost > 11.9f && Lost < 24.1f);

	// Eskil's heavy attack deals 40: one blow is enough.
	FMilHitInfo Hit;
	Hit.Attacker = Eskil;
	Hit.Damage = 40.f;
	TestTrue(TEXT("one heavy blow kills a zealot"), Zealot->ReceiveHit(Hit) == EMilHitResult::Killed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilCompanionTest, "Millennium.Companion.FollowsAndKeepsAway", MIL_TEST_FLAGS)
bool FMilCompanionTest::RunTest(const FString& Parameters)
{
	FMilTestWorld Test;
	AMilPlayerCharacter* Eskil = Test.SpawnPlayer(FVector(0.f, 0.f, 100.f));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMilCompanion* Maren = Test.World->SpawnActor<AMilCompanion>(FVector(-300.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	if (!TestTrue(TEXT("characters spawned"), Eskil && Maren))
	{
		return false;
	}
	Maren->Leader = Eskil;

	TestFalse(TEXT("Maren and Eskil are not hostile"), Eskil->IsHostileTo(Maren));

	Test.Advance(1.f);
	float Distance = FVector::Dist2D(Eskil->GetActorLocation(), Maren->GetActorLocation());
	TestTrue(FString::Printf(TEXT("she stays where she is while Eskil is close (%.0f cm)"), Distance), Distance > 200.f && Distance < 450.f);

	// Eskil moves on: she catches up and stops at a polite distance.
	Eskil->SetActorLocation(Eskil->GetActorLocation() + FVector(2500.f, 0.f, 0.f));
	Test.Advance(7.f);
	Distance = FVector::Dist2D(Eskil->GetActorLocation(), Maren->GetActorLocation());
	TestTrue(FString::Printf(TEXT("she follows Eskil (%.0f cm away)"), Distance), Distance < 450.f);
	TestTrue(FString::Printf(TEXT("she does not crowd him (%.0f cm away)"), Distance), Distance > 150.f);

	// A footman appears in front of Eskil: she backs off to the far side.
	const FVector EskilLocation = Eskil->GetActorLocation();
	AMilFootman* Footman = Test.SpawnFootman(EskilLocation + FVector(350.f, 0.f, 0.f), 180.f, false);
	Test.Advance(5.f);
	const float ToEnemy = FVector::Dist2D(Footman->GetActorLocation(), Maren->GetActorLocation());
	const float ToEskil = FVector::Dist2D(Eskil->GetActorLocation(), Maren->GetActorLocation());
	TestTrue(FString::Printf(TEXT("she keeps away from the enemy (%.0f cm)"), ToEnemy), ToEnemy > 900.f);
	TestTrue(FString::Printf(TEXT("she stays within reach of Eskil (%.0f cm)"), ToEskil), ToEskil < 1100.f);

	// She cannot be hit: nobody is hostile to her.
	TestFalse(TEXT("the Order ignores her"), Footman->IsHostileTo(Maren));
	TestEqual(TEXT("she is unharmed"), Maren->GetHealth(), Maren->GetMaxHealth(), 0.01f);
	return true;
}


namespace
{
	/** Eskil and a Warden Osric without AI, facing each other. */
	struct FMilBossDuel : FMilTestWorld
	{
		AMilPlayerCharacter* Eskil = nullptr;
		AMilWardenOsric* Osric = nullptr;

		explicit FMilBossDuel(float Distance)
		{
			Eskil = SpawnPlayer(FVector(0.f, 0.f, 100.f));
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Osric = World->SpawnActor<AMilWardenOsric>(FVector(Distance, 0.f, 100.f), FRotator(0.f, 180.f, 0.f), Params);
			if (Osric)
			{
				if (AController* Controller = Osric->GetController())
				{
					Controller->UnPossess();
					Controller->Destroy();
				}
				Osric->GetCharacterMovement()->bRunPhysicsWithNoController = true;
				Osric->GetCharacterMovement()->SetDefaultMovementMode();
			}
			Advance(0.3f);
		}

		EMilHitResult EskilHitsOsric(float Damage) const
		{
			FMilHitInfo Hit;
			Hit.Attacker = Eskil;
			Hit.Damage = Damage;
			return Osric->ReceiveHit(Hit);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilBossPhasesTest, "Millennium.Boss.Phases", MIL_TEST_FLAGS)
bool FMilBossPhasesTest::RunTest(const FString& Parameters)
{
	FMilBossDuel Duel(150.f);
	if (!TestTrue(TEXT("characters spawned"), Duel.Eskil && Duel.Osric))
	{
		return false;
	}

	TestEqual(TEXT("the Warden starts in phase 1"), Duel.Osric->GetPhase(), 1);
	TestEqual(TEXT("the Warden has 320 health"), Duel.Osric->GetMaxHealth(), 320.f, 0.01f);

	Duel.EskilHitsOsric(140.f);
	TestEqual(TEXT("below 60 percent the second phase starts"), Duel.Osric->GetPhase(), 2);
	TestTrue(TEXT("he cannot be hurt while he rallies"), Duel.EskilHitsOsric(20.f) == EMilHitResult::Evaded);

	Duel.Advance(1.8f);
	TestTrue(TEXT("after the roar he can be hurt again"), Duel.EskilHitsOsric(20.f) == EMilHitResult::Damaged);

	Duel.EskilHitsOsric(80.f);
	TestEqual(TEXT("below 30 percent the third phase starts"), Duel.Osric->GetPhase(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilBossSlamTest, "Millennium.Boss.Slam", MIL_TEST_FLAGS)
bool FMilBossSlamTest::RunTest(const FString& Parameters)
{
	FMilBossDuel Duel(250.f);
	if (!TestTrue(TEXT("characters spawned"), Duel.Eskil && Duel.Osric))
	{
		return false;
	}

	TestTrue(TEXT("the slam starts"), Duel.Osric->TryActivateAbilityByTag(MilTags::Ability_Attack_Slam));
	Duel.Advance(0.5f);
	TestEqual(TEXT("nothing happens during the warning"), Duel.Eskil->GetHealth(), 100.f, 0.01f);
	Duel.Advance(0.6f);
	TestEqual(TEXT("standing in the ring costs 32 health"), Duel.Eskil->GetHealth(), 68.f, 0.01f);
	TestTrue(TEXT("the slam has a cooldown"), Duel.Osric->GetCooldownRemaining(MilTags::Cooldown_Slam) > 5.f);

	// A raised guard does not help against it.
	Duel.Advance(7.5f);
	Duel.Eskil->RestoreToFull();
	Duel.Eskil->PressAbility(MilTags::Ability_Block);
	TestTrue(TEXT("the slam starts again"), Duel.Osric->TryActivateAbilityByTag(MilTags::Ability_Attack_Slam));
	Duel.Advance(1.1f);
	TestTrue(TEXT("the slam goes through a raised guard"), Duel.Eskil->GetHealth() < 100.f);
	Duel.Eskil->ReleaseAbility(MilTags::Ability_Block);

	// A dodge at the right moment evades it.
	Duel.Advance(7.5f);
	Duel.Eskil->RestoreToFull();
	TestTrue(TEXT("the slam starts a third time"), Duel.Osric->TryActivateAbilityByTag(MilTags::Ability_Attack_Slam));
	Duel.Advance(0.8f);
	Duel.Eskil->PressAbility(MilTags::Ability_Dodge);
	Duel.Advance(0.4f);
	TestEqual(TEXT("a timed dodge evades the slam"), Duel.Eskil->GetHealth(), 100.f, 0.01f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
