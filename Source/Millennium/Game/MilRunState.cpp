#include "Game/MilRunState.h"

#include "Millennium.h"

void UMilRunState::RecordEchoUse(FName EchoName)
{
	++TotalEchoUses;
	++EchoUsesByName.FindOrAdd(EchoName);
	UE_LOG(LogMillennium, Verbose, TEXT("Echo %s used. Debt is now %d."), *EchoName.ToString(), TotalEchoUses);
}

int32 UMilRunState::GetEchoUses(FName EchoName) const
{
	const int32* Uses = EchoUsesByName.Find(EchoName);
	return Uses ? *Uses : 0;
}

void UMilRunState::ResetDebt()
{
	TotalEchoUses = 0;
	EchoUsesByName.Reset();
}
