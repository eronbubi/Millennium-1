#include "AI/MilCombatDirector.h"

#include "GameFramework/Actor.h"

bool UMilCombatDirector::RequestToken(AActor* Attacker)
{
	if (!Attacker)
	{
		return false;
	}

	RemoveStaleTokens();

	if (TokenHolders.Contains(Attacker))
	{
		return true;
	}
	if (TokenHolders.Num() >= MaxTokens)
	{
		return false;
	}

	TokenHolders.Add(Attacker);
	return true;
}

void UMilCombatDirector::ReleaseToken(AActor* Attacker)
{
	TokenHolders.RemoveAll([Attacker](const TWeakObjectPtr<AActor>& Holder)
	{
		return !Holder.IsValid() || Holder.Get() == Attacker;
	});
}

bool UMilCombatDirector::HasToken(const AActor* Attacker) const
{
	return TokenHolders.ContainsByPredicate([Attacker](const TWeakObjectPtr<AActor>& Holder)
	{
		return Holder.Get() == Attacker;
	});
}

int32 UMilCombatDirector::GetActiveTokenCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Holder : TokenHolders)
	{
		if (Holder.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

void UMilCombatDirector::RemoveStaleTokens()
{
	TokenHolders.RemoveAll([](const TWeakObjectPtr<AActor>& Holder)
	{
		return !Holder.IsValid();
	});
}
