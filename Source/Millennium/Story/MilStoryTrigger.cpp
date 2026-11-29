#include "Story/MilStoryTrigger.h"

#include "Characters/MilPlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MilRunState.h"
#include "Kismet/GameplayStatics.h"
#include "Story/MilDialoguePlayer.h"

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
	Box->OnComponentBeginOverlap.AddDynamic(this, &AMilStoryTrigger::HandleOverlap);
}

void AMilStoryTrigger::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<AMilPlayerCharacter>(OtherActor))
	{
		Fire(OtherActor);
	}
}

bool AMilStoryTrigger::Fire(AActor* Visitor)
{
	if (bOnce && bFired)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UMilRunState* RunState = World && World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UMilRunState>() : nullptr;

	// A trigger that already fired in this playthrough stays silent after a reload.
	const FName FiredFlag = bOnce ? FName(*FString::Printf(TEXT("trigger_%s"), *GetName())) : NAME_None;
	if (RunState && !FiredFlag.IsNone())
	{
		if (RunState->HasFlag(FiredFlag))
		{
			bFired = true;
			return false;
		}
		RunState->SetFlag(FiredFlag);
	}
	bFired = true;

	if (RunState)
	{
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
		if (bCheckpoint)
		{
			const FTransform Place = Visitor ? Visitor->GetActorTransform() : GetActorTransform();
			RunState->SetCheckpoint(UGameplayStatics::GetCurrentLevelName(this, true), Place);
			RunState->SaveToSlot();
		}
	}

	if (!DialogueId.IsNone() && World)
	{
		if (UMilDialoguePlayer* Dialogue = World->GetSubsystem<UMilDialoguePlayer>())
		{
			Dialogue->StartDialogue(DialogueId);
		}
	}

	return true;
}
