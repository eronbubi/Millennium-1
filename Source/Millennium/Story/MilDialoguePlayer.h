#pragma once

#include "CoreMinimal.h"
#include "Story/MilStoryData.h"
#include "Subsystems/WorldSubsystem.h"
#include "MilDialoguePlayer.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FMilOnDialogueFinished, FName /*DialogueId*/);

/**
 * Plays dialogues as timed subtitles. One dialogue runs at a time; starting a
 * new one replaces the current one. The HUD reads the current line from here.
 *
 * Voice audio will be attached to the same lines later; the timing already
 * works without it.
 */
UCLASS()
class MILLENNIUM_API UMilDialoguePlayer : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Starts the dialogue with this id from the story data. Returns false if it does not exist. */
	bool StartDialogue(FName DialogueId);

	/** Starts a dialogue that is passed in directly. */
	void PlayDialogue(const FMilDialogue& Dialogue);

	/** Jumps to the next line. */
	void SkipLine();

	void Stop();

	bool IsPlaying() const { return LineIndex != INDEX_NONE; }
	FName GetDialogueId() const { return Current.Id; }

	/** The line on screen right now. Only valid while IsPlaying() is true. */
	FName GetSpeaker() const;
	FText GetText() const;

	/** Fires when the last line of a dialogue has ended. */
	FMilOnDialogueFinished OnDialogueFinished;

private:
	void Advance();

	FMilDialogue Current;
	int32 LineIndex = INDEX_NONE;
	float LineTimeLeft = 0.f;
};
