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

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Prepares the ghost after spawning.
	 * @param InEchoName  Name of the comrade, e.g. "Hale".
	 * @param bWithShield Shows the large ghost shield in front of the body.
	 * @param Lifetime    Seconds until the ghost disappears.
	 */
	void InitEcho(FName InEchoName, bool bWithShield, float Lifetime);

	/** Lets the ghost surge forward, e.g. for Hale's shield bash. */
	void Lunge(float Distance, float Duration);

	FName GetEchoName() const { return EchoName; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UPointLightComponent> Glow;

	FName EchoName;
	float LungeSpeed = 0.f;
	float LungeTimeLeft = 0.f;
};

/**
 * A ring of ghost light that spreads over the ground and a flash of light:
 * the visible burst when an echo acts. Removes itself.
 */
UCLASS()
class MILLENNIUM_API AMilEchoPulse : public AActor
{
	GENERATED_BODY()

public:
	AMilEchoPulse();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * @param Radius   How far the ring spreads, in centimetres.
	 * @param Duration Seconds until the ring has reached Radius and disappears.
	 * @param Color    Colour of the flash.
	 */
	void InitPulse(float Radius, float Duration, const FLinearColor& Color, float LightIntensity);

	/** Spawns a pulse at Location. Returns null in worlds that cannot spawn. */
	static AMilEchoPulse* Spawn(UWorld* World, const FVector& Location, float Radius, float Duration, const FLinearColor& Color, float LightIntensity = 6000.f);

private:
	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere, Category = "Echo")
	TObjectPtr<UPointLightComponent> Flash;

	float TargetRadius = 300.f;
	float TotalTime = 0.4f;
	float Age = 0.f;
	float StartIntensity = 6000.f;
};
