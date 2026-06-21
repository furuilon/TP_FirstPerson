// Arena Deathmatch - per-player replicated score / kills / killstreak.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "SurvivalPlayerState.generated.h"

UCLASS()
class TP_FIRSTPERSON_API ASurvivalPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** Total arena score (AI kills + player kills + combo bonus). */
	UPROPERTY(ReplicatedUsing = OnRep_ArenaScore, BlueprintReadOnly, Category = "Arena")
	int32 ArenaScore = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	int32 Kills = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	int32 Deaths = 0;

	/** Current killstreak (resets to 0 on death). Used for the score combo multiplier. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	int32 Killstreak = 0;

	// --- Server-side mutators (called from the GameMode on authority) ---
	void AddScore(int32 Amount);
	void RegisterKill(int32 BaseScore);
	void RegisterDeath();

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_ArenaScore();
};
