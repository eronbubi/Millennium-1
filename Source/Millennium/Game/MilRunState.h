#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MilRunState.generated.h"

class UMilStoryData;

/** How far the player is in one quest. */
USTRUCT()
struct FMilQuestProgress
{
	GENERATED_BODY()

	/** Index of the objective the player is working on. */
	UPROPERTY()
	int32 ObjectiveIndex = 0;

	/** Progress within that objective. */
	UPROPERTY()
	int32 Count = 0;

	UPROPERTY()
	bool bCompleted = false;
};

/** Everything of a playthrough that is written to disk. */
UCLASS()
class MILLENNIUM_API UMilSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 1;

	/** The debt counter: every echo use of the playthrough. */
	UPROPERTY()
	int32 TotalEchoUses = 0;

	UPROPERTY()
	TMap<FName, int32> EchoUsesByName;

	/** Echoes Eskil has remembered so far. */
	UPROPERTY()
	TArray<FName> UnlockedEchoes;

	UPROPERTY()
	TMap<FName, FMilQuestProgress> Quests;

	/** Free-form story flags, e.g. "met_maren". */
	UPROPERTY()
	TArray<FName> Flags;

	UPROPERTY()
	bool bHasCheckpoint = false;

	UPROPERTY()
	FString CheckpointLevel;

	UPROPERTY()
	FTransform CheckpointTransform;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FMilOnQuestChanged, FName /*QuestId*/);

/**
 * State of the current playthrough. Survives level changes and deaths and can
 * be saved to a slot.
 *
 * Holds the debt counter (every echo use, hidden from the player and quoted by
 * the Lender in the finale), the unlocked echoes, quest progress, story flags
 * and the last checkpoint.
 */
UCLASS()
class MILLENNIUM_API UMilRunState : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Sets where quest definitions come from. Done automatically in the game; tests call it themselves. */
	void SetStoryData(UMilStoryData* InStoryData) { StoryData = InStoryData; }

	// --- Debt ----------------------------------------------------------------

	/** Counts one use of the echo with the given name, e.g. "Hale". */
	void RecordEchoUse(FName EchoName);

	/** Total number of echo uses in this playthrough. */
	UFUNCTION(BlueprintPure, Category = "Debt")
	int32 GetDebt() const;

	int32 GetEchoUses(FName EchoName) const;

	// --- Echoes and flags ----------------------------------------------------

	void UnlockEcho(FName EchoName);
	bool IsEchoUnlocked(FName EchoName) const;

	void SetFlag(FName Flag);
	bool HasFlag(FName Flag) const;

	// --- Quests --------------------------------------------------------------

	/** Starts a quest. Returns false if it is unknown or was already started. */
	bool StartQuest(FName QuestId);

	/**
	 * Tells the quests that something happened, e.g. "kill_footman". Advances
	 * every active quest whose current objective waits for this event.
	 * Returns the number of quests that made progress.
	 */
	int32 NotifyEvent(FName Event, int32 Amount = 1);

	/** True if the current objective of an active quest waits for this event. */
	bool IsWaitingForEvent(FName Event) const;

	bool IsQuestActive(FName QuestId) const;
	bool IsQuestCompleted(FName QuestId) const;
	const FMilQuestProgress* GetQuestProgress(FName QuestId) const;

	/** Title and current objective of the quest shown in the tracker. Returns false if no quest is active. */
	bool GetTrackedQuest(FText& OutTitle, FText& OutObjective) const;

	/** Fires when a quest starts, advances or completes. */
	FMilOnQuestChanged OnQuestChanged;

	/**
	 * Takes the next dialogue that a completed objective asked for. The
	 * dialogue player of the current level picks these up and plays them.
	 */
	bool PopPendingDialogue(FName& OutDialogueId);

	// --- Checkpoint and saving -----------------------------------------------

	void SetCheckpoint(const FString& LevelName, const FTransform& Transform);
	bool GetCheckpoint(FString& OutLevelName, FTransform& OutTransform) const;

	bool SaveToSlot(const FString& SlotName = DefaultSlot) const;
	bool LoadFromSlot(const FString& SlotName = DefaultSlot);

	/**
	 * Goes back to the saved checkpoint after a death. Everything returns to
	 * the saved state except the debt counter: it never forgets an echo use.
	 */
	bool RestoreCheckpointSave(const FString& SlotName = DefaultSlot);

	bool SaveToMemory(TArray<uint8>& OutBytes) const;
	bool LoadFromMemory(const TArray<uint8>& Bytes);

	/** Starts a new playthrough: forgets debt, echoes, quests, flags and checkpoint. */
	void ResetRun();

	static const FString DefaultSlot;

private:
	UMilSaveGame& GetData();
	const UMilSaveGame* GetDataIfAny() const { return Data; }

	UPROPERTY()
	TObjectPtr<UMilSaveGame> Data;

	UPROPERTY()
	TObjectPtr<UMilStoryData> StoryData;

	TArray<FName> PendingDialogues;
};
