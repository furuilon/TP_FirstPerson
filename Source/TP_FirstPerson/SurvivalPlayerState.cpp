// Arena Deathmatch - per-player replicated score / kills / killstreak.

#include "SurvivalPlayerState.h"
#include "Net/UnrealNetwork.h"

void ASurvivalPlayerState::AddScore(int32 Amount)
{
	ArenaScore = FMath::Max(0, ArenaScore + Amount);
	// SetScore drives the engine's built-in score (handy for default scoreboards too).
	SetScore(static_cast<float>(ArenaScore));
}

void ASurvivalPlayerState::RegisterKill(int32 BaseScore)
{
	Kills++;
	Killstreak++;

	// Innovation/playability: every 3rd consecutive kill adds an escalating combo bonus.
	const int32 ComboBonus = (Killstreak / 3) * 10;
	AddScore(BaseScore + ComboBonus);
}

void ASurvivalPlayerState::RegisterDeath()
{
	Deaths++;
	Killstreak = 0;
}

void ASurvivalPlayerState::OnRep_ArenaScore()
{
	// Hook for UI; the HUD polls directly each frame so nothing required here.
}

void ASurvivalPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalPlayerState, ArenaScore);
	DOREPLIFETIME(ASurvivalPlayerState, Kills);
	DOREPLIFETIME(ASurvivalPlayerState, Deaths);
	DOREPLIFETIME(ASurvivalPlayerState, Killstreak);
}
