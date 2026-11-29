#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "MilCharacterBase.generated.h"

class UAbilitySystemComponent;
class UAnimMontage;
class UAnimSequenceBase;
class UGameplayAbility;
class UMilAttributeSet;
class UMilGameplayAbility;
class UStaticMeshComponent;

/** Side a character fights for. Characters of different teams are hostile. */
UENUM(BlueprintType)
enum class EMilTeam : uint8
{
	Player,
	Order,
	Neutral
};

/** Outcome of a hit from the point of view of the character that was hit. */
UENUM(BlueprintType)
enum class EMilHitResult : uint8
{
	/** Nothing happened: the target was dead or invulnerable. */
	Evaded,
	/** Blocked by a raised guard or by Hale's shield. No health damage. */
	Blocked,
	/** Blocked by Hale's shield inside the perfect window. The attacker staggers. */
	PerfectBlocked,
	/** The guard broke: stamina ran out or the hit breaks guards. Reduced damage, the target staggers. */
	GuardBroken,
	/** The hit dealt damage. */
	Damaged,
	/** The hit dealt damage and killed the target. */
	Killed
};

/** One melee hit as it arrives at a target. */
USTRUCT(BlueprintType)
struct FMilHitInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	TObjectPtr<class AMilCharacterBase> Attacker = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	float Damage = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	float PoiseDamage = 0.f;

	/** A raised guard does not stop this hit: the guard breaks instead. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	bool bBreaksGuard = false;

	/** The victim staggers for at least this long when the hit lands or breaks the guard. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	float StaggerDuration = 0.f;

	/** Speed of the shove away from the attacker. Zero uses the victim's own value. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat")
	float PushSpeed = 0.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FMilOnDeath, class AMilCharacterBase* /*Character*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FMilOnHitReceived, class AMilCharacterBase* /*Victim*/, const FMilHitInfo& /*Hit*/, EMilHitResult /*Result*/);

/**
 * Base of Eskil and every enemy: ability system, combat values, hit resolution,
 * stagger and death. Works without any Blueprint or content asset; placeholder
 * visuals are loaded at runtime when they exist.
 */
UCLASS(Abstract)
class MILLENNIUM_API AMilCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMilCharacterBase();

	virtual void Tick(float DeltaSeconds) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystem; }

	const UMilAttributeSet* GetAttributes() const { return Attributes; }

	// --- State ---------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsStaggered() const;

	bool HasStateTag(const FGameplayTag& Tag) const;
	bool IsHostileTo(const AMilCharacterBase* Other) const;

	float GetHealth() const;
	float GetMaxHealth() const;
	float GetStamina() const;
	float GetMaxStamina() const;
	float GetPoise() const;

	// --- Combat --------------------------------------------------------------

	/**
	 * Resolves a hit against this character: evasion, Hale's shield, guard,
	 * damage, stagger and death. Returns what happened.
	 */
	EMilHitResult ReceiveHit(const FMilHitInfo& Hit);

	/** Interrupts the character for Duration seconds. */
	void Stagger(float Duration, bool bHeavy);

	/** Removes stamina and restarts the regeneration delay. */
	void ConsumeStamina(float Amount);

	/** Restores health directly, used by tests and respawns. */
	void RestoreToFull();

	/** Called by the attribute set after health damage was applied. */
	void HandleHealthDamage(float Damage, AActor* InstigatorActor);

	/** Called by the attribute set after poise damage was applied. */
	void HandlePoiseDamage(float PoiseDamage, AActor* InstigatorActor);

	/** True if Target stands inside the frontal arc of this character. */
	bool IsInFront(const AActor* Target, float MinDot = 0.3f) const;

	/** Called on the attacker after one of its hits was resolved. */
	virtual void OnHitDealt(AMilCharacterBase* Victim, EMilHitResult Result) {}

	/** Called on the victim after a hit against it was resolved. */
	virtual void OnHitTaken(const FMilHitInfo& Hit, EMilHitResult Result) {}

	/** Turns the character towards the direction it wants to attack in. */
	virtual void FaceAttackDirection() {}

	/** World direction of a dodge that starts now. */
	virtual FVector GetDodgeDirection() const;

	// --- Abilities -----------------------------------------------------------

	/** Grants an ability and remembers it under Tag so input and AI can trigger it. */
	void GrantAbility(TSubclassOf<UGameplayAbility> AbilityClass, const FGameplayTag& Tag);

	/** Activates the ability registered under Tag. Returns false if it could not start. */
	bool TryActivateAbilityByTag(const FGameplayTag& Tag);

	/** Ends the ability registered under Tag if it is running. */
	void CancelAbilityByTag(const FGameplayTag& Tag);

	bool IsAbilityActive(const FGameplayTag& Tag) const;

	/** Running instance of the ability registered under Tag, or null. */
	UMilGameplayAbility* GetActiveAbility(const FGameplayTag& Tag) const;

	/** Seconds until the cooldown marked by CooldownTag is over. Zero if ready. */
	float GetCooldownRemaining(const FGameplayTag& CooldownTag) const;

	// --- Presentation --------------------------------------------------------

	/** Plays an animation on the upper slot of the animation blueprint. */
	UAnimMontage* PlayAnimation(UAnimSequenceBase* Animation, float PlayRate = 1.f, float BlendIn = 0.1f, float BlendOut = 0.2f);
	void StopAnimation(float BlendOut = 0.15f);

	/** Shows or hides the placeholder shield that marks a raised guard. */
	void SetGuardVisible(bool bVisible);

	/** Moves the character with a constant velocity for a short time, e.g. for dodges and lunges. */
	void ApplyPush(const FVector& Velocity, float Duration);

	/** World time at which Hale's shield was raised, used for the perfect block window. */
	double ShieldwallStartTime = 0.0;

	/** Length of the perfect block window of Hale's shield in seconds. */
	float ShieldwallPerfectWindow = 0.25f;

	FMilOnDeath OnDeath;
	FMilOnHitReceived OnHitReceived;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	EMilTeam Team = EMilTeam::Neutral;

	/** Name shown above enemies and in logs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	FText DisplayName;

protected:
	virtual void BeginPlay() override;

	/** Applies the starting values to the attribute set. */
	virtual void InitializeAttributes();

	/** Grants the abilities of this character. */
	virtual void GrantStartupAbilities() {}

	/** Loads the placeholder mesh and animation blueprint. */
	virtual void SetupVisuals();

	/** Puts on the pieces listed in Gear. */
	void AttachGear(class USkeletalMesh& BodyMesh);

	virtual void Die(AActor* Killer);

	void EndStagger();
	void FreezeDeathPose();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UMilAttributeSet> Attributes;

	/** Thin box in front of the chest, visible while the guard is up. */
	UPROPERTY(VisibleAnywhere, Category = "Presentation")
	TObjectPtr<UStaticMeshComponent> GuardMesh;

	/** Stand-in body, only visible when the placeholder skeletal mesh is missing. */
	UPROPERTY(VisibleAnywhere, Category = "Presentation")
	TObjectPtr<UStaticMeshComponent> FallbackBody;

	/** Weapon in the right hand, e.g. the sword. */
	UPROPERTY(VisibleAnywhere, Category = "Presentation")
	TObjectPtr<UStaticMeshComponent> RightHandItem;

	/** Item in the left hand, e.g. the shield. */
	UPROPERTY(VisibleAnywhere, Category = "Presentation")
	TObjectPtr<UStaticMeshComponent> LeftHandItem;

	/** Placement of the hand items relative to the hand bones. */
	UPROPERTY(EditAnywhere, Category = "Presentation")
	FTransform RightHandItemOffset = FTransform::Identity;

	UPROPERTY(EditAnywhere, Category = "Presentation")
	FTransform LeftHandItemOffset = FTransform::Identity;

	/** Speed at which a damaging hit pushes this character away from the attacker. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float KnockbackSpeed = 260.f;

	// --- Tuning --------------------------------------------------------------

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StartMaxHealth = 100.f;

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StartMaxStamina = 100.f;

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StartMaxPoise = 30.f;

	/** Stamina per second while regenerating. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StaminaRegenRate = 28.f;

	/** Seconds without stamina use before regeneration starts. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StaminaRegenDelay = 0.9f;

	/** Regeneration multiplier while the guard is up. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float GuardStaminaRegenFactor = 0.25f;

	/** Stamina drained per point of blocked damage. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float BlockStaminaPerDamage = 1.2f;

	/** Share of the damage that still gets through when the guard breaks. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float GuardBreakDamageFactor = 0.5f;

	/** Seconds without poise damage before poise is fully restored. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float PoiseResetDelay = 4.f;

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float PoiseBreakStaggerDuration = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float GuardBreakStaggerDuration = 1.4f;

	/** Multiplier on every stagger of this character. Bosses recover faster. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float StaggerDurationScale = 1.f;

	/** How long an attacker reels after hitting Hale's shield in the perfect window. */
	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float PerfectBlockStaggerDuration = 1.8f;

	UPROPERTY(EditAnywhere, Category = "Combat|Values")
	float WalkSpeed = 520.f;

	const TCHAR* MeshPath = nullptr;
	const TCHAR* RightHandMeshPath = nullptr;
	const TCHAR* LeftHandMeshPath = nullptr;

	/** Material for every slot of the body mesh: what the character wears underneath. */
	const TCHAR* BodyMaterialPath = nullptr;

	/** A rigid piece of armour or clothing that follows one bone. */
	struct FMilGearPiece
	{
		const TCHAR* MeshPath;
		FName Bone;
	};

	/**
	 * Gear is modelled around the body in its reference pose, in the space of
	 * the body mesh (Tools/blender/make_gear.py). Each piece is attached so that
	 * it sits there in the reference pose and then moves with its bone.
	 */
	TArray<FMilGearPiece> Gear;

private:
	/** Sends damage through the ability system so the attribute set can react to it. */
	void ApplyDamageEffect(AMilCharacterBase* Attacker, float Damage, float PoiseDamage);

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityHandles;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> GearComponents;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> HitLightAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> HitHeavyAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> DeathAnim;

	FTimerHandle StaggerTimer;
	FTimerHandle DeathPoseTimer;
	double LastStaminaUseTime = -1000.0;
	double LastPoiseDamageTime = -1000.0;
	bool bDead = false;
};
