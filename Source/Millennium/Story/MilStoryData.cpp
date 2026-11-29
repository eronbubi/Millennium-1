#include "Story/MilStoryData.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Millennium.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void UMilStoryData::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const FString Directory = FPaths::ProjectContentDir() / TEXT("Data");
	const int32 Failed = LoadDirectory(Directory);
	UE_LOG(LogMillennium, Log, TEXT("Story data loaded: %d dialogues, %d quests, %d files failed."), Dialogues.Num(), Quests.Num(), Failed);
}

int32 UMilStoryData::LoadDirectory(const FString& Directory)
{
	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *Directory, TEXT("*.json"), true, false);
	Files.Sort();

	int32 Failed = 0;
	for (const FString& File : Files)
	{
		FString Text;
		FString Error;
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			Error = TEXT("file could not be read");
		}
		else
		{
			AddFromJson(Text, Error);
		}

		if (!Error.IsEmpty())
		{
			++Failed;
			UE_LOG(LogMillennium, Error, TEXT("Story data %s: %s"), *File, *Error);
		}
	}
	return Failed;
}

float UMilStoryData::EstimateLineDuration(const FString& Text)
{
	TArray<FString> Words;
	Text.ParseIntoArrayWS(Words);
	return FMath::Clamp(1.2f + Words.Num() * 0.33f, 1.8f, 9.f);
}

bool UMilStoryData::AddFromJson(const FString& JsonText, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("invalid JSON: %s"), *Reader->GetErrorMessage());
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* DialogueArray = nullptr;
	if (Root->TryGetArrayField(TEXT("dialogues"), DialogueArray))
	{
		for (const TSharedPtr<FJsonValue>& Value : *DialogueArray)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			FString Id;
			if (!Object.IsValid() || !Object->TryGetStringField(TEXT("id"), Id) || Id.IsEmpty())
			{
				OutError = TEXT("a dialogue has no id");
				return false;
			}

			FMilDialogue Dialogue;
			Dialogue.Id = FName(*Id);

			const TArray<TSharedPtr<FJsonValue>>* LineArray = nullptr;
			if (Object->TryGetArrayField(TEXT("lines"), LineArray))
			{
				for (const TSharedPtr<FJsonValue>& LineValue : *LineArray)
				{
					const TSharedPtr<FJsonObject> LineObject = LineValue->AsObject();
					FString Text;
					if (!LineObject.IsValid() || !LineObject->TryGetStringField(TEXT("text"), Text) || Text.IsEmpty())
					{
						OutError = FString::Printf(TEXT("dialogue %s has a line without text"), *Id);
						return false;
					}

					FMilDialogueLine Line;
					FString Speaker;
					if (LineObject->TryGetStringField(TEXT("speaker"), Speaker))
					{
						Line.Speaker = FName(*Speaker);
					}
					Line.Text = FText::FromString(Text);

					double Duration = 0.0;
					Line.Duration = LineObject->TryGetNumberField(TEXT("duration"), Duration) && Duration > 0.0
						? static_cast<float>(Duration)
						: EstimateLineDuration(Text);
					Dialogue.Lines.Add(Line);
				}
			}

			if (Dialogue.Lines.IsEmpty())
			{
				OutError = FString::Printf(TEXT("dialogue %s has no lines"), *Id);
				return false;
			}
			Dialogues.Add(Dialogue.Id, MoveTemp(Dialogue));
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* QuestArray = nullptr;
	if (Root->TryGetArrayField(TEXT("quests"), QuestArray))
	{
		for (const TSharedPtr<FJsonValue>& Value : *QuestArray)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			FString Id;
			if (!Object.IsValid() || !Object->TryGetStringField(TEXT("id"), Id) || Id.IsEmpty())
			{
				OutError = TEXT("a quest has no id");
				return false;
			}

			FMilQuestDef Quest;
			Quest.Id = FName(*Id);

			FString Title;
			Object->TryGetStringField(TEXT("title"), Title);
			Quest.Title = FText::FromString(Title);

			FString Type;
			Quest.bMain = !Object->TryGetStringField(TEXT("type"), Type) || Type != TEXT("side");

			const TArray<TSharedPtr<FJsonValue>>* ObjectiveArray = nullptr;
			if (Object->TryGetArrayField(TEXT("objectives"), ObjectiveArray))
			{
				for (const TSharedPtr<FJsonValue>& ObjectiveValue : *ObjectiveArray)
				{
					const TSharedPtr<FJsonObject> ObjectiveObject = ObjectiveValue->AsObject();
					FString ObjectiveId;
					if (!ObjectiveObject.IsValid() || !ObjectiveObject->TryGetStringField(TEXT("id"), ObjectiveId) || ObjectiveId.IsEmpty())
					{
						OutError = FString::Printf(TEXT("quest %s has an objective without id"), *Id);
						return false;
					}

					FMilObjectiveDef Objective;
					Objective.Id = FName(*ObjectiveId);

					FString Text;
					ObjectiveObject->TryGetStringField(TEXT("text"), Text);
					Objective.Text = FText::FromString(Text);

					// The event defaults to the objective id, so simple objectives need one name only.
					FString Event;
					Objective.Event = ObjectiveObject->TryGetStringField(TEXT("event"), Event) && !Event.IsEmpty() ? FName(*Event) : Objective.Id;

					int32 Count = 1;
					Objective.Count = ObjectiveObject->TryGetNumberField(TEXT("count"), Count) ? FMath::Max(1, Count) : 1;

					FString CompleteDialogue;
					if (ObjectiveObject->TryGetStringField(TEXT("on_complete_dialogue"), CompleteDialogue) && !CompleteDialogue.IsEmpty())
					{
						Objective.CompleteDialogue = FName(*CompleteDialogue);
					}

					FString UnlockEcho;
					if (ObjectiveObject->TryGetStringField(TEXT("on_complete_unlock_echo"), UnlockEcho) && !UnlockEcho.IsEmpty())
					{
						Objective.UnlockEcho = FName(*UnlockEcho);
					}
					Quest.Objectives.Add(Objective);
				}
			}

			if (Quest.Objectives.IsEmpty())
			{
				OutError = FString::Printf(TEXT("quest %s has no objectives"), *Id);
				return false;
			}
			Quests.Add(Quest.Id, MoveTemp(Quest));
		}
	}

	return true;
}
