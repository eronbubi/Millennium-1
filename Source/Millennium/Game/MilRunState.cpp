#include "Game/MilRunState.h"

#include "Kismet/GameplayStatics.h"
#include "Millennium.h"
#include "Story/MilStoryData.h"

const FString UMilRunState::DefaultSlot = TEXT("Millennium_Slot1");

void UMilRunState::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	StoryData = Collection.InitializeDependency<UMilStoryData>();
	GetData();
}

UMilSaveGame& UMilRunState::GetData()
{
	if (!Data)
	{
		Data = NewObject<UMilSaveGame>(this);
	}
	return *Data;
}

void UMilRunState::ResetRun()
{
	Data = NewObject<UMilSaveGame>(this);
}

// --- Debt --------------------------------------------------------------------

void UMilRunState::RecordEchoUse(FName EchoName)
{
	UMilSaveGame& Save = GetData();
	++Save.TotalEchoUses;
	++Save.EchoUsesByName.FindOrAdd(EchoName);
	UE_LOG(LogMillennium, Verbose, TEXT("Echo %s used. Debt is now %d."), *EchoName.ToString(), Save.TotalEchoUses);
}

int32 UMilRunState::GetDebt() const
{
	return Data ? Data->TotalEchoUses : 0;
}

int32 UMilRunState::GetEchoUses(FName EchoName) const
{
	const int32* Uses = Data ? Data->EchoUsesByName.Find(EchoName) : nullptr;
	return Uses ? *Uses : 0;
}

// --- Echoes and flags --------------------------------------------------------

void UMilRunState::UnlockEcho(FName EchoName)
{
	GetData().UnlockedEchoes.AddUnique(EchoName);
}

bool UMilRunState::IsEchoUnlocked(FName EchoName) const
{
	return Data && Data->UnlockedEchoes.Contains(EchoName);
}

void UMilRunState::SetFlag(FName Flag)
{
	GetData().Flags.AddUnique(Flag);
}

bool UMilRunState::HasFlag(FName Flag) const
{
	return Data && Data->Flags.Contains(Flag);
}

// --- Quests ------------------------------------------------------------------

bool UMilRunState::StartQuest(FName QuestId)
{
	if (!StoryData || !StoryData->FindQuest(QuestId))
	{
		UE_LOG(LogMillennium, Warning, TEXT("Quest %s cannot start: it is not defined."), *QuestId.ToString());
		return false;
	}

	UMilSaveGame& Save = GetData();
	if (Save.Quests.Contains(QuestId))
	{
		return false;
	}

	Save.Quests.Add(QuestId, FMilQuestProgress());
	OnQuestChanged.Broadcast(QuestId);
	return true;
}

int32 UMilRunState::NotifyEvent(FName Event, int32 Amount)
{
	if (!StoryData || !Data || Event.IsNone() || Amount <= 0)
	{
		return 0;
	}

	TArray<FName> Changed;
	for (TPair<FName, FMilQuestProgress>& Entry : Data->Quests)
	{
		FMilQuestProgress& Progress = Entry.Value;
		if (Progress.bCompleted)
		{
			continue;
		}

		const FMilQuestDef* Quest = StoryData->FindQuest(Entry.Key);
		if (!Quest || !Quest->Objectives.IsValidIndex(Progress.ObjectiveIndex))
		{
			continue;
		}

		const FMilObjectiveDef& Objective = Quest->Objectives[Progress.ObjectiveIndex];
		if (Objective.Event != Event)
		{
			continue;
		}

		Progress.Count += Amount;
		if (Progress.Count >= Objective.Count)
		{
			if (!Objective.CompleteDialogue.IsNone())
			{
				PendingDialogues.Add(Objective.CompleteDialogue);
			}
			if (!Objective.UnlockEcho.IsNone())
			{
				Data->UnlockedEchoes.AddUnique(Objective.UnlockEcho);
			}
			Progress.Count = 0;
			++Progress.ObjectiveIndex;
			if (Progress.ObjectiveIndex >= Quest->Objectives.Num())
			{
				Progress.bCompleted = true;
				UE_LOG(LogMillennium, Log, TEXT("Quest %s completed."), *Entry.Key.ToString());
			}
		}
		Changed.Add(Entry.Key);
	}

	// Listeners may start further quests, so they run after the loop.
	for (const FName& QuestId : Changed)
	{
		OnQuestChanged.Broadcast(QuestId);
	}
	return Changed.Num();
}

bool UMilRunState::IsWaitingForEvent(FName Event) const
{
	if (!StoryData || !Data || Event.IsNone())
	{
		return false;
	}

	for (const TPair<FName, FMilQuestProgress>& Entry : Data->Quests)
	{
		if (Entry.Value.bCompleted)
		{
			continue;
		}
		const FMilQuestDef* Quest = StoryData->FindQuest(Entry.Key);
		if (Quest && Quest->Objectives.IsValidIndex(Entry.Value.ObjectiveIndex) && Quest->Objectives[Entry.Value.ObjectiveIndex].Event == Event)
		{
			return true;
		}
	}
	return false;
}

bool UMilRunState::RestoreCheckpointSave(const FString& SlotName)
{
	const int32 Debt = GetDebt();
	const TMap<FName, int32> DebtByName = Data ? Data->EchoUsesByName : TMap<FName, int32>();

	if (!LoadFromSlot(SlotName))
	{
		return false;
	}

	Data->TotalEchoUses = Debt;
	Data->EchoUsesByName = DebtByName;
	PendingDialogues.Reset();
	return true;
}

bool UMilRunState::PopPendingDialogue(FName& OutDialogueId)
{
	if (PendingDialogues.IsEmpty())
	{
		return false;
	}
	OutDialogueId = PendingDialogues[0];
	PendingDialogues.RemoveAt(0);
	return true;
}

const FMilQuestProgress* UMilRunState::GetQuestProgress(FName QuestId) const
{
	return Data ? Data->Quests.Find(QuestId) : nullptr;
}

bool UMilRunState::IsQuestActive(FName QuestId) const
{
	const FMilQuestProgress* Progress = GetQuestProgress(QuestId);
	return Progress && !Progress->bCompleted;
}

bool UMilRunState::IsQuestCompleted(FName QuestId) const
{
	const FMilQuestProgress* Progress = GetQuestProgress(QuestId);
	return Progress && Progress->bCompleted;
}

bool UMilRunState::GetTrackedQuest(FText& OutTitle, FText& OutObjective) const
{
	if (!StoryData || !Data)
	{
		return false;
	}

	// The main quest comes first; a side quest is only shown when no main quest is open.
	const FMilQuestDef* Tracked = nullptr;
	const FMilQuestProgress* TrackedProgress = nullptr;
	for (const TPair<FName, FMilQuestProgress>& Entry : Data->Quests)
	{
		if (Entry.Value.bCompleted)
		{
			continue;
		}
		const FMilQuestDef* Quest = StoryData->FindQuest(Entry.Key);
		if (!Quest || !Quest->Objectives.IsValidIndex(Entry.Value.ObjectiveIndex))
		{
			continue;
		}
		if (!Tracked || (Quest->bMain && !Tracked->bMain))
		{
			Tracked = Quest;
			TrackedProgress = &Entry.Value;
		}
	}

	if (!Tracked)
	{
		return false;
	}

	const FMilObjectiveDef& Objective = Tracked->Objectives[TrackedProgress->ObjectiveIndex];
	OutTitle = Tracked->Title;
	OutObjective = Objective.Count > 1
		? FText::FromString(FString::Printf(TEXT("%s  %d/%d"), *Objective.Text.ToString(), TrackedProgress->Count, Objective.Count))
		: Objective.Text;
	return true;
}

// --- Checkpoint and saving ---------------------------------------------------

void UMilRunState::SetCheckpoint(const FString& LevelName, const FTransform& Transform)
{
	UMilSaveGame& Save = GetData();
	Save.bHasCheckpoint = true;
	Save.CheckpointLevel = LevelName;
	Save.CheckpointTransform = Transform;
}

bool UMilRunState::GetCheckpoint(FString& OutLevelName, FTransform& OutTransform) const
{
	if (!Data || !Data->bHasCheckpoint)
	{
		return false;
	}
	OutLevelName = Data->CheckpointLevel;
	OutTransform = Data->CheckpointTransform;
	return true;
}

bool UMilRunState::SaveToSlot(const FString& SlotName) const
{
	return Data && UGameplayStatics::SaveGameToSlot(Data, SlotName, 0);
}

bool UMilRunState::LoadFromSlot(const FString& SlotName)
{
	UMilSaveGame* Loaded = Cast<UMilSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Loaded)
	{
		return false;
	}
	Data = Loaded;
	return true;
}

bool UMilRunState::SaveToMemory(TArray<uint8>& OutBytes) const
{
	return Data && UGameplayStatics::SaveGameToMemory(Data, OutBytes);
}

bool UMilRunState::LoadFromMemory(const TArray<uint8>& Bytes)
{
	UMilSaveGame* Loaded = Cast<UMilSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!Loaded)
	{
		return false;
	}
	Data = Loaded;
	return true;
}
