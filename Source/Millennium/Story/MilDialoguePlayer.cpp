#include "Story/MilDialoguePlayer.h"

#include "Components/AudioComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MilRunState.h"
#include "Kismet/GameplayStatics.h"
#include "Millennium.h"
#include "Sound/SoundBase.h"

TStatId UMilDialoguePlayer::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMilDialoguePlayer, STATGROUP_Tickables);
}

FString UMilDialoguePlayer::GetVoiceAssetPath(FName DialogueId, int32 LineIndex)
{
	const FString AssetName = FString::Printf(TEXT("%s_%02d"), *DialogueId.ToString(), LineIndex + 1);
	return FString::Printf(TEXT("%s/%s.%s"), MilAssets::VoiceFolder, *AssetName, *AssetName);
}

bool UMilDialoguePlayer::StartDialogue(FName DialogueId)
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UMilStoryData* StoryData = GameInstance ? GameInstance->GetSubsystem<UMilStoryData>() : nullptr;
	const FMilDialogue* Dialogue = StoryData ? StoryData->FindDialogue(DialogueId) : nullptr;
	if (!Dialogue)
	{
		UE_LOG(LogMillennium, Warning, TEXT("Dialogue %s is not defined."), *DialogueId.ToString());
		return false;
	}

	PlayDialogue(*Dialogue);
	return true;
}

void UMilDialoguePlayer::PlayDialogue(const FMilDialogue& Dialogue)
{
	if (Dialogue.Lines.IsEmpty())
	{
		return;
	}
	Current = Dialogue;
	StartLine(0);
}

void UMilDialoguePlayer::StartLine(int32 Index)
{
	StopVoice();

	LineIndex = Index;
	LineTimeLeft = Current.Lines[Index].Duration;

	// A spoken line stays on screen for as long as its recording, plus a breath.
	USoundBase* Voice = Current.Id.IsNone() ? nullptr : MilAssets::Load<USoundBase>(*GetVoiceAssetPath(Current.Id, Index));
	if (Voice)
	{
		LineTimeLeft = Voice->GetDuration() + PauseAfterVoice;
		VoiceComponent = UGameplayStatics::SpawnSound2D(this, Voice, VoiceVolume);
		bLineHasVoice = true;
	}
	else
	{
		bLineHasVoice = false;
	}
}

void UMilDialoguePlayer::StopVoice()
{
	if (UAudioComponent* Component = VoiceComponent.Get())
	{
		Component->Stop();
	}
	VoiceComponent.Reset();
}

void UMilDialoguePlayer::Tick(float DeltaTime)
{
	if (LineIndex == INDEX_NONE)
	{
		// Nothing is playing: start a dialogue that a quest asked for, if any.
		const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		UMilRunState* RunState = GameInstance ? GameInstance->GetSubsystem<UMilRunState>() : nullptr;
		FName Pending;
		if (RunState && RunState->PopPendingDialogue(Pending))
		{
			StartDialogue(Pending);
		}
		return;
	}

	LineTimeLeft -= DeltaTime;
	if (LineTimeLeft <= 0.f)
	{
		Advance();
	}
}

void UMilDialoguePlayer::SkipLine()
{
	if (LineIndex != INDEX_NONE)
	{
		Advance();
	}
}

void UMilDialoguePlayer::Stop()
{
	StopVoice();
	LineIndex = INDEX_NONE;
	LineTimeLeft = 0.f;
	bLineHasVoice = false;
}

void UMilDialoguePlayer::Advance()
{
	const int32 Next = LineIndex + 1;
	if (Current.Lines.IsValidIndex(Next))
	{
		StartLine(Next);
		return;
	}

	const FName FinishedId = Current.Id;
	Stop();
	OnDialogueFinished.Broadcast(FinishedId);
}

FName UMilDialoguePlayer::GetSpeaker() const
{
	return Current.Lines.IsValidIndex(LineIndex) ? Current.Lines[LineIndex].Speaker : NAME_None;
}

FText UMilDialoguePlayer::GetText() const
{
	return Current.Lines.IsValidIndex(LineIndex) ? Current.Lines[LineIndex].Text : FText::GetEmpty();
}
