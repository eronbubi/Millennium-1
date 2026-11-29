#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MilRunState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Story/MilDialoguePlayer.h"
#include "Story/MilStoryData.h"

#define MIL_STORY_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	const TCHAR* const SampleStory = TEXT(R"JSON(
	{
	  "dialogues": [
	    { "id": "greeting", "lines": [
	        { "speaker": "Maren", "text": "You walked out of the tomb.", "duration": 2.0 },
	        { "text": "The wind answers for him." }
	    ] }
	  ],
	  "quests": [
	    { "id": "main", "title": "The Unfallen", "objectives": [
	        { "id": "leave_tomb", "text": "Leave the tomb" },
	        { "id": "guards", "text": "Defeat the guards", "event": "kill_footman", "count": 3, "on_complete_dialogue": "greeting", "on_complete_unlock_echo": "Hale" },
	        { "id": "osric", "text": "Defeat Warden Osric", "event": "kill_osric" }
	    ] },
	    { "id": "side", "title": "The Shieldbearer's Stone", "type": "side", "objectives": [
	        { "id": "find_grave", "text": "Find Hale's grave" }
	    ] }
	  ]
	}
	)JSON");

	/**
	 * A bare game instance. The story classes are game instance subsystems
	 * and have to be created inside one, even when they are used on their own.
	 */
	UGameInstance* MakeGameInstance()
	{
		return NewObject<UGameInstance>(GEngine);
	}

	UMilStoryData* MakeSampleStory(UGameInstance* GameInstance)
	{
		UMilStoryData* Story = NewObject<UMilStoryData>(GameInstance);
		FString Error;
		Story->AddFromJson(SampleStory, Error);
		return Story;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilStoryDataParseTest, "Millennium.Story.ParseJson", MIL_STORY_TEST_FLAGS)
bool FMilStoryDataParseTest::RunTest(const FString& Parameters)
{
	UMilStoryData* Story = NewObject<UMilStoryData>(MakeGameInstance());
	FString Error;
	TestTrue(TEXT("sample story parses"), Story->AddFromJson(SampleStory, Error));
	TestTrue(TEXT("no error text"), Error.IsEmpty());
	TestEqual(TEXT("one dialogue"), Story->GetDialogueCount(), 1);
	TestEqual(TEXT("two quests"), Story->GetQuestCount(), 2);

	const FMilDialogue* Greeting = Story->FindDialogue(TEXT("greeting"));
	if (TestNotNull(TEXT("dialogue found"), Greeting))
	{
		TestEqual(TEXT("two lines"), Greeting->Lines.Num(), 2);
		TestEqual(TEXT("speaker is read"), Greeting->Lines[0].Speaker, FName(TEXT("Maren")));
		TestEqual(TEXT("given duration is used"), Greeting->Lines[0].Duration, 2.f, 0.001f);
		TestTrue(TEXT("narration has no speaker"), Greeting->Lines[1].Speaker.IsNone());
		TestTrue(TEXT("missing duration is estimated"), Greeting->Lines[1].Duration >= 1.8f);
	}

	const FMilQuestDef* Main = Story->FindQuest(TEXT("main"));
	if (TestNotNull(TEXT("quest found"), Main))
	{
		TestTrue(TEXT("quests are main by default"), Main->bMain);
		TestEqual(TEXT("three objectives"), Main->Objectives.Num(), 3);
		TestEqual(TEXT("event defaults to the objective id"), Main->Objectives[0].Event, FName(TEXT("leave_tomb")));
		TestEqual(TEXT("explicit event is read"), Main->Objectives[1].Event, FName(TEXT("kill_footman")));
		TestEqual(TEXT("count is read"), Main->Objectives[1].Count, 3);
	}
	const FMilQuestDef* Side = Story->FindQuest(TEXT("side"));
	TestTrue(TEXT("side quest is marked"), Side && !Side->bMain);

	FString BadError;
	TestFalse(TEXT("broken JSON is rejected"), Story->AddFromJson(TEXT("{ \"dialogues\": [ { \"id\": "), BadError));
	TestFalse(TEXT("broken JSON reports an error"), BadError.IsEmpty());

	FString EmptyError;
	TestFalse(TEXT("dialogue without lines is rejected"), Story->AddFromJson(TEXT("{ \"dialogues\": [ { \"id\": \"empty\", \"lines\": [] } ] }"), EmptyError));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilStoryContentTest, "Millennium.Story.ProjectContentLoads", MIL_STORY_TEST_FLAGS)
bool FMilStoryContentTest::RunTest(const FString& Parameters)
{
	UMilStoryData* Story = NewObject<UMilStoryData>(MakeGameInstance());
	const int32 Failed = Story->LoadDirectory(FPaths::ProjectContentDir() / TEXT("Data"));
	TestEqual(TEXT("every story file loads"), Failed, 0);
	TestTrue(TEXT("dialogues were found"), Story->GetDialogueCount() > 0);
	TestTrue(TEXT("quests were found"), Story->GetQuestCount() > 0);

	// Every dialogue a quest refers to has to exist.
	for (const TCHAR* QuestId : { TEXT("graybox_trial"), TEXT("r1_main"), TEXT("r1_side_hale") })
	{
		const FMilQuestDef* Quest = Story->FindQuest(QuestId);
		if (!TestNotNull(FString::Printf(TEXT("quest %s exists"), QuestId), Quest))
		{
			continue;
		}
		for (const FMilObjectiveDef& Objective : Quest->Objectives)
		{
			if (!Objective.CompleteDialogue.IsNone())
			{
				TestNotNull(FString::Printf(TEXT("dialogue %s of quest %s exists"), *Objective.CompleteDialogue.ToString(), QuestId),
					Story->FindDialogue(Objective.CompleteDialogue));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilQuestProgressTest, "Millennium.Story.QuestProgress", MIL_STORY_TEST_FLAGS)
bool FMilQuestProgressTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = MakeGameInstance();
	UMilRunState* Run = NewObject<UMilRunState>(GameInstance);
	Run->SetStoryData(MakeSampleStory(GameInstance));

	TestFalse(TEXT("unknown quest does not start"), Run->StartQuest(TEXT("does_not_exist")));
	TestTrue(TEXT("quest starts"), Run->StartQuest(TEXT("main")));
	TestFalse(TEXT("quest does not start twice"), Run->StartQuest(TEXT("main")));
	TestTrue(TEXT("quest is active"), Run->IsQuestActive(TEXT("main")));

	FText Title;
	FText Objective;
	TestTrue(TEXT("tracker has a quest"), Run->GetTrackedQuest(Title, Objective));
	TestEqual(TEXT("tracker title"), Title.ToString(), FString(TEXT("The Unfallen")));
	TestEqual(TEXT("tracker shows the first objective"), Objective.ToString(), FString(TEXT("Leave the tomb")));

	TestTrue(TEXT("the quest waits for its current event"), Run->IsWaitingForEvent(TEXT("leave_tomb")));
	TestFalse(TEXT("the quest does not wait for a later event yet"), Run->IsWaitingForEvent(TEXT("kill_osric")));

	TestEqual(TEXT("an unrelated event changes nothing"), Run->NotifyEvent(TEXT("kill_footman")), 0);
	TestEqual(TEXT("the right event advances the quest"), Run->NotifyEvent(TEXT("leave_tomb")), 1);

	Run->GetTrackedQuest(Title, Objective);
	TestEqual(TEXT("tracker shows the counter"), Objective.ToString(), FString(TEXT("Defeat the guards  0/3")));

	Run->NotifyEvent(TEXT("kill_footman"));
	Run->NotifyEvent(TEXT("kill_footman"));
	Run->GetTrackedQuest(Title, Objective);
	TestEqual(TEXT("counter counts"), Objective.ToString(), FString(TEXT("Defeat the guards  2/3")));

	FName Pending;
	TestFalse(TEXT("no dialogue before the objective is done"), Run->PopPendingDialogue(Pending));
	TestFalse(TEXT("no echo before the objective is done"), Run->IsEchoUnlocked(TEXT("Hale")));
	Run->NotifyEvent(TEXT("kill_footman"));
	TestTrue(TEXT("completed objective queues its dialogue"), Run->PopPendingDialogue(Pending));
	TestEqual(TEXT("queued dialogue id"), Pending, FName(TEXT("greeting")));
	TestTrue(TEXT("completed objective unlocks its echo"), Run->IsEchoUnlocked(TEXT("Hale")));

	// A side quest never pushes the main quest out of the tracker.
	Run->StartQuest(TEXT("side"));
	Run->GetTrackedQuest(Title, Objective);
	TestEqual(TEXT("main quest stays tracked"), Objective.ToString(), FString(TEXT("Defeat Warden Osric")));

	Run->NotifyEvent(TEXT("kill_osric"));
	TestTrue(TEXT("quest completes"), Run->IsQuestCompleted(TEXT("main")));
	TestFalse(TEXT("completed quest is not active"), Run->IsQuestActive(TEXT("main")));

	Run->GetTrackedQuest(Title, Objective);
	TestEqual(TEXT("side quest is tracked once the main quest is done"), Title.ToString(), FString(TEXT("The Shieldbearer's Stone")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilSaveRoundTripTest, "Millennium.Story.SaveRoundTrip", MIL_STORY_TEST_FLAGS)
bool FMilSaveRoundTripTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = MakeGameInstance();
	UMilStoryData* Story = MakeSampleStory(GameInstance);

	UMilRunState* Run = NewObject<UMilRunState>(GameInstance);
	Run->SetStoryData(Story);
	Run->RecordEchoUse(TEXT("Hale"));
	Run->RecordEchoUse(TEXT("Hale"));
	Run->RecordEchoUse(TEXT("Runa"));
	Run->UnlockEcho(TEXT("Hale"));
	Run->SetFlag(TEXT("met_maren"));
	Run->StartQuest(TEXT("main"));
	Run->NotifyEvent(TEXT("leave_tomb"));
	Run->NotifyEvent(TEXT("kill_footman"));
	Run->SetCheckpoint(TEXT("L_Shrine"), FTransform(FRotator(0.f, 90.f, 0.f), FVector(100.f, 200.f, 300.f)));

	TArray<uint8> Bytes;
	TestTrue(TEXT("state saves"), Run->SaveToMemory(Bytes));
	TestTrue(TEXT("save has content"), Bytes.Num() > 0);

	UMilRunState* Loaded = NewObject<UMilRunState>(GameInstance);
	Loaded->SetStoryData(Story);
	TestTrue(TEXT("state loads"), Loaded->LoadFromMemory(Bytes));

	TestEqual(TEXT("debt survives"), Loaded->GetDebt(), 3);
	TestEqual(TEXT("uses per echo survive"), Loaded->GetEchoUses(TEXT("Hale")), 2);
	TestTrue(TEXT("unlocked echo survives"), Loaded->IsEchoUnlocked(TEXT("Hale")));
	TestFalse(TEXT("locked echo stays locked"), Loaded->IsEchoUnlocked(TEXT("Runa")));
	TestTrue(TEXT("flag survives"), Loaded->HasFlag(TEXT("met_maren")));

	const FMilQuestProgress* Progress = Loaded->GetQuestProgress(TEXT("main"));
	if (TestNotNull(TEXT("quest progress survives"), Progress))
	{
		TestEqual(TEXT("objective index survives"), Progress->ObjectiveIndex, 1);
		TestEqual(TEXT("objective count survives"), Progress->Count, 1);
	}

	FString Level;
	FTransform Place;
	TestTrue(TEXT("checkpoint survives"), Loaded->GetCheckpoint(Level, Place));
	TestEqual(TEXT("checkpoint level"), Level, FString(TEXT("L_Shrine")));
	TestTrue(TEXT("checkpoint location"), Place.GetLocation().Equals(FVector(100.f, 200.f, 300.f), 0.01f));

	Loaded->ResetRun();
	TestEqual(TEXT("a new playthrough starts without debt"), Loaded->GetDebt(), 0);
	TestFalse(TEXT("a new playthrough has no quests"), Loaded->IsQuestActive(TEXT("main")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilCheckpointTest, "Millennium.Story.CheckpointKeepsDebt", MIL_STORY_TEST_FLAGS)
bool FMilCheckpointTest::RunTest(const FString& Parameters)
{
	const FString Slot = TEXT("Millennium_AutomationTest");

	UGameInstance* GameInstance = MakeGameInstance();
	UMilRunState* Run = NewObject<UMilRunState>(GameInstance);
	Run->SetStoryData(MakeSampleStory(GameInstance));

	Run->StartQuest(TEXT("main"));
	Run->RecordEchoUse(TEXT("Hale"));
	TestTrue(TEXT("checkpoint is saved to disk"), Run->SaveToSlot(Slot));

	// After the checkpoint Eskil gets further, calls two more echoes and dies.
	Run->NotifyEvent(TEXT("leave_tomb"));
	Run->SetFlag(TEXT("after_checkpoint"));
	Run->RecordEchoUse(TEXT("Hale"));
	Run->RecordEchoUse(TEXT("Runa"));

	TestTrue(TEXT("checkpoint is restored from disk"), Run->RestoreCheckpointSave(Slot));

	const FMilQuestProgress* Progress = Run->GetQuestProgress(TEXT("main"));
	TestTrue(TEXT("quest progress goes back to the checkpoint"), Progress && Progress->ObjectiveIndex == 0);
	TestFalse(TEXT("flags set after the checkpoint are gone"), Run->HasFlag(TEXT("after_checkpoint")));
	TestEqual(TEXT("the debt counter keeps every echo use"), Run->GetDebt(), 3);
	TestEqual(TEXT("uses per echo are kept"), Run->GetEchoUses(TEXT("Hale")), 2);

	UGameplayStatics::DeleteGameInSlot(Slot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMilDialoguePlaybackTest, "Millennium.Story.DialoguePlayback", MIL_STORY_TEST_FLAGS)
bool FMilDialoguePlaybackTest::RunTest(const FString& Parameters)
{
	UMilStoryData* Story = MakeSampleStory(MakeGameInstance());
	const FMilDialogue* Greeting = Story->FindDialogue(TEXT("greeting"));
	if (!TestNotNull(TEXT("dialogue found"), Greeting))
	{
		return false;
	}

	// The dialogue player belongs to a world. The world is never ticked here,
	// so time only passes through the Tick calls below.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("MilDialogueTestWorld"));
	ON_SCOPE_EXIT { World->DestroyWorld(false); };

	UMilDialoguePlayer* Player = World->GetSubsystem<UMilDialoguePlayer>();
	if (!TestNotNull(TEXT("dialogue player exists"), Player))
	{
		return false;
	}

	FName Finished;
	Player->OnDialogueFinished.AddLambda([&Finished](FName Id) { Finished = Id; });

	TestFalse(TEXT("nothing plays at first"), Player->IsPlaying());
	Player->PlayDialogue(*Greeting);
	TestTrue(TEXT("dialogue plays"), Player->IsPlaying());
	TestEqual(TEXT("first speaker"), Player->GetSpeaker(), FName(TEXT("Maren")));
	TestEqual(TEXT("first line"), Player->GetText().ToString(), FString(TEXT("You walked out of the tomb.")));

	Player->Tick(1.5f);
	TestEqual(TEXT("line stays for its duration"), Player->GetText().ToString(), FString(TEXT("You walked out of the tomb.")));

	Player->Tick(0.6f);
	TestEqual(TEXT("next line follows"), Player->GetText().ToString(), FString(TEXT("The wind answers for him.")));
	TestTrue(TEXT("no finish before the last line ends"), Finished.IsNone());

	Player->SkipLine();
	TestFalse(TEXT("dialogue ends after the last line"), Player->IsPlaying());
	TestEqual(TEXT("finish is reported"), Finished, FName(TEXT("greeting")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
