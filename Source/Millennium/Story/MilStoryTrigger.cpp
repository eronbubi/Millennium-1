#include "Story/MilStoryTrigger.h"

#include "Characters/MilPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MilGameMode.h"
#include "Game/MilRunState.h"
#include "Kismet/GameplayStatics.h"
#include "Story/MilDialoguePlayer.h"
#include "TimerManager.h"

AMilStoryTrigger::AMilStoryTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	SetRootComponent(Box);
}

void AMilStoryTrigger::BeginPlay()
{
	Super::BeginPlay();

	// Polling instead of overlap events: a trigger may have to wait for its
	// conditions while Eskil already stands inside it.
	GetWorldTimerManager().SetTimer(CheckTimer, this, &AMilStoryTrigger::CheckForVisitor, 0.25f, true);
}

FName AMilStoryTrigger::GetFiredFlag() const
{
	return FName(*FString::Printf(TEXT("trigger_%s"), *GetName()));
}

bool AMilStoryTrigger::CanFire(const UMilRunState* RunState) const
{
	if (bFired)
	{
		return false;
	}
	if (!RunState)
	{
		return true;
	}
	if (RunState->HasFlag(GetFiredFlag()))
	{
		return false;
	}
	if (!RequiredFlag.IsNone() && !RunState->HasFlag(RequiredFlag))
	{
		return false;
	}
	// A quest event is only reported when a quest is waiting for it, unless
	// this trigger starts that quest itself.
	if (!EventName.IsNone() && StartQuestId.IsNone() && !RunState->IsWaitingForEvent(EventName))
	{
		return false;
	}
	return true;
}

void AMilStoryTrigger::CheckForVisitor()
{
	if (bFired)
	{
		GetWorldTimerManager().ClearTimer(CheckTimer);
		return;
	}

	TArray<AActor*> Visitors;
	Box->GetOverlappingActors(Visitors, AMilPlayerCharacter::StaticClass());
	if (Visitors.Num() > 0)
	{
		Fire(Visitors[0]);
	}
}

bool AMilStoryTrigger::Fire(AActor* Visitor)
{
	UWorld* World = GetWorld();
	UMilRunState* RunState = World && World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr;

	if (!CanFire(RunState))
	{
		// Fired in an earlier attempt of this playthrough: stay silent.
		if (RunState && RunState->HasFlag(GetFiredFlag()))
		{
			bFired = true;
		}
		return false;
	}

	if (RunState)
	{
		// The checkpoint is saved before anything else happens, so that
		// returning to it runs this trigger again.
		if (bCheckpoint)
		{
			const FTransform Place = Visitor ? Visitor->GetActorTransform() : GetActorTransform();
			RunState->SetCheckpoint(UGameplayStatics::GetCurrentLevelName(this, true), Place);
			RunState->SaveToSlot();
		}

		RunState->SetFlag(GetFiredFlag());

		if (!UnlockEchoName.IsNone())
		{
			RunState->UnlockEcho(UnlockEchoName);
		}
		if (!FlagName.IsNone())
		{
			RunState->SetFlag(FlagName);
		}
		if (!StartQuestId.IsNone())
		{
			RunState->StartQuest(StartQuestId);
		}
		if (!EventName.IsNone())
		{
			RunState->NotifyEvent(EventName);
		}
	}
	bFired = true;

	if (World)
	{
		if (AMilGameMode* GameMode = World->GetAuthGameMode<AMilGameMode>())
		{
			if (!SpawnEncounter.IsNone())
			{
				GameMode->SpawnEncounter(SpawnEncounter);
			}
			if (bSpawnCompanion)
			{
				GameMode->SpawnCompanion();
			}
		}

		if (!DialogueId.IsNone())
		{
			if (UMilDialoguePlayer* Dialogue = World->GetSubsystem<UMilDialoguePlayer>())
			{
				Dialogue->StartDialogue(DialogueId);
			}
		}
	}

	return true;
}
