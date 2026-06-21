// Arena Deathmatch - lightweight chase/attack AI (no Behavior Tree assets required).

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

UCLASS()
class TP_FIRSTPERSON_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

protected:
	/** How often (seconds) the AI re-evaluates its target and re-paths. */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	float ThinkInterval = 0.2f;

	FTimerHandle ThinkTimerHandle;

	/** Runs on the server only: pick nearest living player, chase, and attack in range. */
	void Think();

	/** Returns the closest alive player pawn, or nullptr. */
	AActor* FindNearestPlayer() const;
};
