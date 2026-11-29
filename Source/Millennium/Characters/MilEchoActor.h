#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilEchoActor.generated.h"

class UPointLightComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * Visible form of an echo: the ghost of one of Eskil's fallen comrades.
 *
 * Purely presentational. All ghosts share one body, one animation set and one
 * material; what they do is decided by the echo ability that spawns them.
 */
UCLASS()
class MILLENNIUM_API AMilEchoActor : public AActor
{
	GENERATED_BODY()

public:
	AMilEchoActor();

	/**
	 * Prepares the ghost after spawning.
	 * @param InEchoName  Name of the comrade, e.g. "Hale".
	 * @param bWithShield Shows the large ghost shield in front of the body.
	 * @param Lifetime    Seconds until the ghost disappears.
	 */
	void InitEcho(FName InEchoName, bool bWithShield, float Lifetime);

	FName GetEchoName() const { return EchoName; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UPointLightComponent> Glow;

	FName EchoName;
};
