// Arena Deathmatch - global match state replicated to every client.

#include "SurvivalGameState.h"
#include "Net/UnrealNetwork.h"

void ASurvivalGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalGameState, TargetScore);
	DOREPLIFETIME(ASurvivalGameState, EnemiesAlive);
	DOREPLIFETIME(ASurvivalGameState, bMatchOver);
	DOREPLIFETIME(ASurvivalGameState, WinnerName);
}
