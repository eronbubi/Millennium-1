#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MilStoryData.generated.h"

/** One spoken line with its subtitle. */
struct FMilDialogueLine
{
	/** Name shown in front of the subtitle, e.g. "Maren". Empty for narration. */
	FName Speaker;

	FText Text;

	/** Seconds the line stays on screen. */
	float Duration = 0.f;
};

/** A conversation: lines that play one after another. */
struct FMilDialogue
{
	FName Id;
	TArray<FMilDialogueLine> Lines;
};

/** One step of a quest. */
struct FMilObjectiveDef
{
	FName Id;

	/** Text shown in the quest tracker. */
	FText Text;

	/** Game event that advances this objective, e.g. "kill_footman". */
	FName Event;

	/** How many times the event has to happen. */
	int32 Count = 1;

	/** Dialogue that plays when the objective is completed. Optional. */
	FName CompleteDialogue;

	/** Echo Eskil remembers when the objective is completed, e.g. "Hale". Optional. */
	FName UnlockEcho;
};

/** A quest: objectives that have to be completed in order. */
struct FMilQuestDef
{
	FName Id;
	FText Title;

	/** Main quests drive the story; side quests are optional. */
	bool bMain = true;

	TArray<FMilObjectiveDef> Objectives;
};

/**
 * All written story content of the game: dialogues and quest definitions.
 *
 * The content lives as JSON files in Content/Data, so it can be written,
 * reviewed and versioned as text. It is loaded once when the game starts.
 */
UCLASS()
class MILLENNIUM_API UMilStoryData : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FMilDialogue* FindDialogue(FName Id) const { return Dialogues.Find(Id); }
	const FMilQuestDef* FindQuest(FName Id) const { return Quests.Find(Id); }

	int32 GetDialogueCount() const { return Dialogues.Num(); }
	int32 GetQuestCount() const { return Quests.Num(); }

	/**
	 * Adds the dialogues and quests of one JSON document. Returns false and
	 * fills OutError if the text is not valid. Also used by tests.
	 */
	bool AddFromJson(const FString& JsonText, FString& OutError);

	/** Loads every *.json file below Directory. Returns the number of files that failed. */
	int32 LoadDirectory(const FString& Directory);

	/** Reading time of a subtitle: long enough to read it without hurrying. */
	static float EstimateLineDuration(const FString& Text);

private:
	TMap<FName, FMilDialogue> Dialogues;
	TMap<FName, FMilQuestDef> Quests;
};
