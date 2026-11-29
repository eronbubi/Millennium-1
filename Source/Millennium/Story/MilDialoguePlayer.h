#pragma once

#include "CoreMinimal.h"
#include "Story/MilStoryData.h"
#include "Subsystems/WorldSubsystem.h"
#include "MilDialoguePlayer.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FMilOnDialogueFinished, FName /*DialogueId*/);

class UAudioComponent;

/**
 * Plays dialogues as subtitles with voice. One dialogue runs at a time;
 * starting a new one replaces the current one. The HUD reads the current line
 * from here.
 *
 * The recording of a line is found by name: line 3 of dialogue "r1_awakening"
 * is the sound asset r1_awakening_03 in the voice folder. A line without a
 * recording is shown for the duration from the story data instead.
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

	/** True if the line on screen has a recording. */
	bool HasVoice() const { return bLineHasVoice; }

	/** Seconds until the line on screen ends. */
	float GetLineTimeLeft() const { return LineTimeLeft; }

	/** Object path of the recording that belongs to a line. LineIndex starts at 0. */
	static FString GetVoiceAssetPath(FName DialogueId, int32 LineIndex);

	/** Fires when the last line of a dialogue has ended. */
	FMilOnDialogueFinished OnDialogueFinished;

	/** Silence after a spoken line before the next one starts, in seconds. */
	float PauseAfterVoice = 0.45f;

	float VoiceVolume = 1.f;

private:
	void StartLine(int32 Index);
	void StopVoice();
	void Advance();

	FMilDialogue Current;
	int32 LineIndex = INDEX_NONE;
	float LineTimeLeft = 0.f;
	bool bLineHasVoice = false;
	TWeakObjectPtr<UAudioComponent> VoiceComponent;
};
