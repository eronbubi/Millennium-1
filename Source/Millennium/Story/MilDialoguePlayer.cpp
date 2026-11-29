#include "Story/MilDialoguePlayer.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MilRunState.h"
#include "Millennium.h"

TStatId UMilDialoguePlayer::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMilDialoguePlayer, STATGROUP_Tickables);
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
	LineIndex = 0;
	LineTimeLeft = Current.Lines[0].Duration;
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
	LineIndex = INDEX_NONE;
	LineTimeLeft = 0.f;
}

void UMilDialoguePlayer::Advance()
{
	++LineIndex;
	if (Current.Lines.IsValidIndex(LineIndex))
	{
		LineTimeLeft = Current.Lines[LineIndex].Duration;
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
