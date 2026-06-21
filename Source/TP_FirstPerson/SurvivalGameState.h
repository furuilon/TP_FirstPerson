// Arena Deathmatch - global match state replicated to every client.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "SurvivalGameState.generated.h"

UCLASS()
class TP_FIRSTPERSON_API ASurvivalGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	/** Score required to win the match. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	int32 TargetScore = 200;

	/** Number of AI enemies currently alive in the arena. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	int32 EnemiesAlive = 0;

	/** True once a player has reached the target score. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	bool bMatchOver = false;

	/** Display name of the winning player (valid when bMatchOver). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Arena")
	FString WinnerName;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
