#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MilCombatDirector.generated.h"

/**
 * Decides how many enemies may attack Eskil at the same time.
 *
 * An enemy asks for an attack token before it closes in and returns it when
 * its attack is over. Enemies without a token keep their distance. This keeps
 * group fights hard but readable.
 */
UCLASS()
class MILLENNIUM_API UMilCombatDirector : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Returns true if Attacker holds a token after the call. */
	bool RequestToken(AActor* Attacker);

	void ReleaseToken(AActor* Attacker);

	bool HasToken(const AActor* Attacker) const;

	int32 GetActiveTokenCount() const;

	/**
	 * Number of enemies that may attack at once. One for the first encounters
	 * of the game; later regions raise it.
	 */
	int32 MaxTokens = 1;

private:
	void RemoveStaleTokens();

	TArray<TWeakObjectPtr<AActor>> TokenHolders;
};
