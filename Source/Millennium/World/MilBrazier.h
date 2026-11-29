#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilBrazier.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 * A fire that lights its surroundings: an iron bowl with a flame and a warm,
 * flickering light. Without the bowl it is a bare flame, used above candles.
 *
 * The flame is a glowing shape that wavers; it stands in until the game has
 * real fire effects.
 */
UCLASS()
class MILLENNIUM_API AMilBrazier : public AActor
{
	GENERATED_BODY()

public:
	AMilBrazier();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Shows the iron fire bowl. Off for a bare flame. */
	UPROPERTY(EditAnywhere, Category = "Fire")
	bool bShowBowl = true;

	/** Brightness of the fire in candelas. */
	UPROPERTY(EditAnywhere, Category = "Fire")
	float LightIntensity = 40.f;

	UPROPERTY(EditAnywhere, Category = "Fire")
	float LightRadius = 1000.f;

	UPROPERTY(EditAnywhere, Category = "Fire")
	bool bCastShadows = false;

	/** Height of the flame in centimetres. */
	UPROPERTY(EditAnywhere, Category = "Fire")
	float FlameHeight = 55.f;

	/** Height of the fire above the actor's origin, in centimetres. */
	UPROPERTY(EditAnywhere, Category = "Fire")
	float FireOffset = 112.f;

private:
	void ApplySettings();

	UPROPERTY(VisibleAnywhere, Category = "Fire")
	TObjectPtr<UStaticMeshComponent> Bowl;

	UPROPERTY(VisibleAnywhere, Category = "Fire")
	TObjectPtr<UStaticMeshComponent> Flame;

	UPROPERTY(VisibleAnywhere, Category = "Fire")
	TObjectPtr<UPointLightComponent> Light;

	FVector FlameBaseScale = FVector::OneVector;
	float Seed = 0.f;
};
