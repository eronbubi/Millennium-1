#include "Game/MilFeedback.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

UMilFeedback* UMilFeedback::Get(const UObject* Context)
{
	const UWorld* World = (GEngine && Context) ? GEngine->GetWorldFromContextObject(Context, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UMilFeedback>() : nullptr;
}

double UMilFeedback::Now() const
{
	// Real time: hit stop slows the game down, the feedback should not slow with it.
	return GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
}

void UMilFeedback::AddFloatingText(const FVector& Location, const FString& Text, const FLinearColor& Color, float Scale)
{
	FMilFloatingText& Entry = FloatingTexts.AddDefaulted_GetRef();
	Entry.Location = Location;
	Entry.Text = Text;
	Entry.Color = Color;
	Entry.Scale = Scale;
	Entry.StartTime = Now();
}

const TArray<FMilFloatingText>& UMilFeedback::GetFloatingTexts()
{
	const double Time = Now();
	FloatingTexts.RemoveAll([Time](const FMilFloatingText& Entry) { return Time - Entry.StartTime > FloatingTextLifetime; });
	return FloatingTexts;
}

void UMilFeedback::ShowHint(FName Key, const FString& Text, float Duration, int32 MaxTimes)
{
	int32& Count = HintCounts.FindOrAdd(Key);
	if (Count >= MaxTimes || Hints.ContainsByPredicate([Key](const FHint& Hint) { return Hint.Key == Key; }))
	{
		return;
	}
	++Count;

	if (Hints.IsEmpty())
	{
		HintStartTime = Now();
	}
	FHint& Hint = Hints.AddDefaulted_GetRef();
	Hint.Key = Key;
	Hint.Text = Text;
	Hint.Duration = Duration;
}

bool UMilFeedback::GetCurrentHint(FString& OutText, float& OutAlpha)
{
	const double Time = Now();
	while (!Hints.IsEmpty() && Time - HintStartTime > Hints[0].Duration)
	{
		HintStartTime += Hints[0].Duration;
		Hints.RemoveAt(0);
		if (Hints.IsEmpty() || Time - HintStartTime > Hints[0].Duration)
		{
			// The queue stood still for a while: the next hint starts now.
			HintStartTime = Time;
		}
	}

	if (Hints.IsEmpty())
	{
		return false;
	}

	const float Age = static_cast<float>(Time - HintStartTime);
	const float Left = Hints[0].Duration - Age;
	OutText = Hints[0].Text;
	OutAlpha = FMath::Clamp(FMath::Min(Age / 0.3f, Left / 0.6f), 0.f, 1.f);
	return true;
}

void UMilFeedback::NotifyEchoRefused(FName EchoName)
{
	EchoRefusedTimes.Add(EchoName, Now());
}

float UMilFeedback::GetSecondsSinceEchoRefused(FName EchoName) const
{
	const double* Time = EchoRefusedTimes.Find(EchoName);
	return Time ? static_cast<float>(Now() - *Time) : 1000.f;
}
