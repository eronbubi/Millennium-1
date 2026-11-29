#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "MilGameplayEffects.generated.h"

/**
 * Instant hit. Magnitudes come from the caller:
 * Data.Damage for health and Data.Poise for poise.
 */
UCLASS()
class MILLENNIUM_API UMilGE_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UMilGE_Damage();
};

/** Instant healing by Data.Heal. */
UCLASS()
class MILLENNIUM_API UMilGE_Heal : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UMilGE_Heal();
};

/**
 * Cooldown marker. Lasts Data.Duration seconds. The ability adds its own
 * cooldown tag to the spec as a dynamic granted tag.
 */
UCLASS()
class MILLENNIUM_API UMilGE_Cooldown : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UMilGE_Cooldown();
};

/**
 * Runa's healing over time. Lasts Data.Duration seconds and heals Data.Heal
 * every MendPeriod seconds, starting with the moment it is applied.
 */
UCLASS()
class MILLENNIUM_API UMilGE_Mend : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UMilGE_Mend();

	/** Seconds between two healing ticks. */
	static constexpr float MendPeriod = 0.5f;
};
