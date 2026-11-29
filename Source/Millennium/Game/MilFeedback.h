#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MilFeedback.generated.h"

/** A short word that rises from a point in the world, e.g. "BLOCKED". */
struct FMilFloatingText
{
	FVector Location = FVector::ZeroVector;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Scale = 1.f;
	double StartTime = 0.0;
};

/**
 * Collects what the HUD should tell the player about the fight: floating words
 * at the place where something happened, and one-line hints that explain a
 * rule the first time it matters. Gameplay code only reports; the HUD draws.
 */
UCLASS()
class MILLENNIUM_API UMilFeedback : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The feedback collector of the world that Context lives in, or null. */
	static UMilFeedback* Get(const UObject* Context);

	/** Seconds a floating text stays visible. */
	static constexpr float FloatingTextLifetime = 1.1f;

	void AddFloatingText(const FVector& Location, const FString& Text, const FLinearColor& Color, float Scale = 1.4f);

	/**
	 * Queues a hint. Hints are shown one after the other.
	 * @param Key      Identifies the hint, so it is not repeated endlessly.
	 * @param MaxTimes How often this hint may be shown in this level.
	 */
	void ShowHint(FName Key, const FString& Text, float Duration = 7.f, int32 MaxTimes = 1);

	/** Floating texts that are still visible. */
	const TArray<FMilFloatingText>& GetFloatingTexts();

	/** The hint on screen right now. Returns false if there is none. */
	bool GetCurrentHint(FString& OutText, float& OutAlpha);

	/** Marks an echo as "pressed but not ready", so the HUD can flash its row. */
	void NotifyEchoRefused(FName EchoName);

	/** Seconds since the echo was last refused, or a large number. */
	float GetSecondsSinceEchoRefused(FName EchoName) const;

private:
	struct FHint
	{
		FName Key;
		FString Text;
		float Duration = 0.f;
	};

	double Now() const;

	TArray<FMilFloatingText> FloatingTexts;
	TArray<FHint> Hints;
	TMap<FName, int32> HintCounts;
	TMap<FName, double> EchoRefusedTimes;
	double HintStartTime = -1.0;
};
