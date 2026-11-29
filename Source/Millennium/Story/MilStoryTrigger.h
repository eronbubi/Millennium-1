#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilStoryTrigger.generated.h"

class UBoxComponent;

/**
 * A place in the level where the story moves on. When Eskil walks in, it can
 * start a dialogue, start a quest, report a quest event, set a story flag,
 * unlock an echo and set the checkpoint. Every field is optional.
 */
UCLASS()
class MILLENNIUM_API AMilStoryTrigger : public AActor
{
	GENERATED_BODY()

public:
	AMilStoryTrigger();

	/** Runs the actions of this trigger. Returns false if it had already fired. */
	bool Fire(AActor* Visitor);

	/** Dialogue to play, by id from the story data. */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName DialogueId;

	/** Quest to start. */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName StartQuestId;

	/** Quest event to report, e.g. "leave_tomb". */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName EventName;

	/** Story flag to set. */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName FlagName;

	/** Echo to unlock, e.g. "Hale". */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName UnlockEchoName;

	/** Makes this place the point where Eskil returns after dying, and saves the game. */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bCheckpoint = false;

	/** A trigger normally fires once per playthrough. */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bOnce = true;

	UPROPERTY(VisibleAnywhere, Category = "Story")
	TObjectPtr<UBoxComponent> Box;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bFired = false;
};
