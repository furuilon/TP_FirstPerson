// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - server-authoritative match rules (enemy waves, scoring, win, respawn).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TP_FirstPersonGameMode.generated.h"

class AEnemyCharacter;
class ASurvivalPlayerState;

UCLASS(minimalapi)
class ATP_FirstPersonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATP_FirstPersonGameMode();

	/** Called on the server whenever a player or enemy dies (from HealthComponent::OnDeath handlers). */
	void NotifyActorKilled(AActor* VictimActor, AController* KillerController, AActor* DamageCauser);

protected:
	virtual void BeginPlay() override;

	/** Enemy class to spawn. Defaults to the C++ AEnemyCharacter; set to BP_Enemy for nicer visuals. */
	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	TSubclassOf<AEnemyCharacter> EnemyClass;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	int32 MaxConcurrentEnemies = 8;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	float SpawnInterval = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	float SpawnRadius = 4000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	float MinSpawnDistanceFromPlayers = 1200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	int32 TargetScore = 200;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	int32 EnemyKillScore = 10;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	int32 PlayerKillScore = 50;

	UPROPERTY(EditDefaultsOnly, Category = "Arena")
	float RespawnDelay = 3.0f;

private:
	FTimerHandle SpawnTimerHandle;

	void SpawnTick();
	void SpawnEnemy();
	bool FindEnemySpawnLocation(FVector& OutLocation) const;
	int32 CountAliveEnemies() const;

	void RespawnPlayer(AController* Controller);
	void EndMatch(ASurvivalPlayerState* Winner);
};
