#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MilRunState.generated.h"

/**
 * State of the current playthrough that survives level changes and deaths.
 *
 * Holds the debt counter: every use of an echo is counted here without the
 * player seeing it. The Lender quotes the total in the finale.
 */
UCLASS()
class MILLENNIUM_API UMilRunState : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Counts one use of the echo with the given name, e.g. "Hale". */
	void RecordEchoUse(FName EchoName);

	/** Total number of echo uses in this playthrough. */
	UFUNCTION(BlueprintPure, Category = "Debt")
	int32 GetDebt() const { return TotalEchoUses; }

	/** Number of uses of one echo. */
	int32 GetEchoUses(FName EchoName) const;

	void ResetDebt();

private:
	UPROPERTY()
	int32 TotalEchoUses = 0;

	UPROPERTY()
	TMap<FName, int32> EchoUsesByName;
};
