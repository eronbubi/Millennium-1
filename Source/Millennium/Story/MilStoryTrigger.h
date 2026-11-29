#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilStoryTrigger.generated.h"

class UBoxComponent;
class UMilRunState;

/**
 * A place in the level where the story moves on. When Eskil walks in, it can
 * start a dialogue, start a quest, report a quest event, set a story flag,
 * unlock an echo, spawn an encounter, bring in Maren and set the checkpoint.
 * Every field is optional.
 *
 * A trigger waits until its conditions are met: the required flag is set and,
 * if it reports a quest event, a quest is actually waiting for that event.
 * Eskil can stand inside it the whole time; it fires as soon as it may.
 */
UCLASS()
class MILLENNIUM_API AMilStoryTrigger : public AActor
{
	GENERATED_BODY()

public:
	AMilStoryTrigger();

	/** Runs the actions of this trigger. Returns false if it did not fire. */
	bool Fire(AActor* Visitor);

	/** True if the conditions of this trigger are met right now. */
	bool CanFire(const UMilRunState* RunState) const;

	bool HasFired() const { return bFired; }

	/** Story flag that has to be set before this trigger fires. */
	UPROPERTY(EditAnywhere, Category = "Story|Condition")
	FName RequiredFlag;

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

	/** Echo to unlock, e.g. "Runa". */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName UnlockEchoName;

	/** Enemy spawn points with this encounter name spawn their enemies. */
	UPROPERTY(EditAnywhere, Category = "Story")
	FName SpawnEncounter;

	/** Maren appears and walks with Eskil from now on. */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bSpawnCompanion = false;

	/** Makes this place the point where Eskil returns after dying, and saves the game. */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bCheckpoint = false;

	UPROPERTY(VisibleAnywhere, Category = "Story")
	TObjectPtr<UBoxComponent> Box;

protected:
	virtual void BeginPlay() override;

private:
	/** Fires the trigger if Eskil stands in it and the conditions are met. */
	void CheckForVisitor();

	/** Name of the flag that remembers that this trigger has fired. */
	FName GetFiredFlag() const;

	FTimerHandle CheckTimer;
	bool bFired = false;
};
