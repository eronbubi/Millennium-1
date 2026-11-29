#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilGate.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

/**
 * A double gate that swings open once a story flag is set, e.g. when the
 * Warden has fallen. Its leaves block the way while it is shut. The gate
 * opens towards its +X side.
 */
UCLASS()
class MILLENNIUM_API AMilGate : public AActor
{
	GENERATED_BODY()

public:
	AMilGate();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** The gate opens once this flag is set in the run state. */
	UPROPERTY(EditAnywhere, Category = "Gate")
	FName RequiredFlag;

	/** Width of the whole opening, both leaves together, in cm. */
	UPROPERTY(EditAnywhere, Category = "Gate")
	float Width = 520.f;

	UPROPERTY(EditAnywhere, Category = "Gate")
	float Height = 560.f;

	UPROPERTY(EditAnywhere, Category = "Gate")
	float Thickness = 22.f;

	/** Seconds the leaves take to swing open. */
	UPROPERTY(EditAnywhere, Category = "Gate")
	float OpenTime = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Gate")
	TObjectPtr<UMaterialInterface> LeafMaterial;

	bool IsOpen() const { return OpenAmount >= 1.f; }

private:
	void Layout();

	UPROPERTY(VisibleAnywhere, Category = "Gate")
	TObjectPtr<USceneComponent> LeftHinge;

	UPROPERTY(VisibleAnywhere, Category = "Gate")
	TObjectPtr<USceneComponent> RightHinge;

	UPROPERTY(VisibleAnywhere, Category = "Gate")
	TObjectPtr<UStaticMeshComponent> LeftLeaf;

	UPROPERTY(VisibleAnywhere, Category = "Gate")
	TObjectPtr<UStaticMeshComponent> RightLeaf;

	float OpenAmount = 0.f;
	bool bOpening = false;
	float NextCheckTime = 0.f;
};
