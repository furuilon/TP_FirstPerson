// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - server-authoritative match rules.

#include "TP_FirstPersonGameMode.h"
#include "TP_FirstPersonCharacter.h"
#include "EnemyCharacter.h"
#include "SurvivalGameState.h"
#include "SurvivalPlayerState.h"
#include "ArenaHUD.h"
#include "NavigationSystem.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ATP_FirstPersonGameMode::ATP_FirstPersonGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character (unchanged from template)
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	if (PlayerPawnClassFinder.Succeeded())
	{
		DefaultPawnClass = PlayerPawnClassFinder.Class;
	}

	// Wire up our custom state & HUD classes.
	GameStateClass = ASurvivalGameState::StaticClass();
	PlayerStateClass = ASurvivalPlayerState::StaticClass();
	HUDClass = AArenaHUD::StaticClass();

	// Default enemy is the code-driven C++ enemy (works with no imported art).
	EnemyClass = AEnemyCharacter::StaticClass();
}

void ATP_FirstPersonGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (ASurvivalGameState* GS = GetWorld()->GetGameState<ASurvivalGameState>())
	{
		GS->TargetScore = TargetScore;
	}

	// Begin spawning enemies (server only - GameMode never exists on clients).
	GetWorldTimerManager().SetTimer(SpawnTimerHandle, this, &ATP_FirstPersonGameMode::SpawnTick, SpawnInterval, true, 1.0f);
}

void ATP_FirstPersonGameMode::SpawnTick()
{
	ASurvivalGameState* GS = GetWorld()->GetGameState<ASurvivalGameState>();
	if (GS && GS->bMatchOver)
	{
		return;
	}

	if (CountAliveEnemies() < MaxConcurrentEnemies)
	{
		SpawnEnemy();
	}

	if (GS)
	{
		GS->EnemiesAlive = CountAliveEnemies();
	}
}

void ATP_FirstPersonGameMode::SpawnEnemy()
{
	if (!EnemyClass)
	{
		return;
	}

	FVector SpawnLocation;
	if (!FindEnemySpawnLocation(SpawnLocation))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	GetWorld()->SpawnActor<AEnemyCharacter>(EnemyClass, SpawnLocation, FRotator::ZeroRotator, Params);
}

bool ATP_FirstPersonGameMode::FindEnemySpawnLocation(FVector& OutLocation) const
{
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSys)
	{
		return false;
	}

	TArray<FVector> PlayerLocs;
	for (TActorIterator<ATP_FirstPersonCharacter> It(GetWorld()); It; ++It)
	{
		if (*It && It->IsAlive())
		{
			PlayerLocs.Add(It->GetActorLocation());
		}
	}

	FVector Origin = FVector::ZeroVector;
	if (PlayerLocs.Num() > 0)
	{
		Origin = PlayerLocs[FMath::RandHelper(PlayerLocs.Num())];
	}

	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		FNavLocation Result;
		if (NavSys->GetRandomReachablePointInRadius(Origin, SpawnRadius, Result))
		{
			bool bTooClose = false;
			for (const FVector& P : PlayerLocs)
			{
				if (FVector::DistSquared(Result.Location, P) < MinSpawnDistanceFromPlayers * MinSpawnDistanceFromPlayers)
				{
					bTooClose = true;
					break;
				}
			}
			if (!bTooClose)
			{
				OutLocation = Result.Location + FVector(0.f, 0.f, 95.f);
				return true;
			}
		}
	}

	return false;
}

int32 ATP_FirstPersonGameMode::CountAliveEnemies() const
{
	int32 Count = 0;
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (*It && It->IsAlive())
		{
			Count++;
		}
	}
	return Count;
}

void ATP_FirstPersonGameMode::NotifyActorKilled(AActor* VictimActor, AController* KillerController, AActor* DamageCauser)
{
	ASurvivalGameState* GS = GetWorld()->GetGameState<ASurvivalGameState>();
	if (GS && GS->bMatchOver)
	{
		return;
	}

	ASurvivalPlayerState* KillerPS = KillerController ? KillerController->GetPlayerState<ASurvivalPlayerState>() : nullptr;

	if (Cast<AEnemyCharacter>(VictimActor) != nullptr)
	{
		// AI enemy killed -> reward the shooter.
		AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(VictimActor);
		if (KillerPS)
		{
			KillerPS->RegisterKill(Enemy->ScoreValue);
		}
		if (GS)
		{
			GS->EnemiesAlive = CountAliveEnemies();
		}
	}
	else if (ATP_FirstPersonCharacter* DeadPlayer = Cast<ATP_FirstPersonCharacter>(VictimActor))
	{
		AController* VictimController = DeadPlayer->GetController();

		// Award a frag only for a genuine PvP kill (different player).
		if (KillerPS && KillerController && KillerController != VictimController)
		{
			KillerPS->RegisterKill(PlayerKillScore);
		}

		if (ASurvivalPlayerState* VictimPS = VictimController ? VictimController->GetPlayerState<ASurvivalPlayerState>() : nullptr)
		{
			VictimPS->RegisterDeath();
		}

		// Respawn the dead player after a short delay.
		if (VictimController)
		{
			FTimerHandle Tmp;
			FTimerDelegate Del = FTimerDelegate::CreateUObject(this, &ATP_FirstPersonGameMode::RespawnPlayer, VictimController);
			GetWorldTimerManager().SetTimer(Tmp, Del, RespawnDelay, false);
		}
	}

	// Victory check.
	if (KillerPS && KillerPS->ArenaScore >= TargetScore)
	{
		EndMatch(KillerPS);
	}
}

void ATP_FirstPersonGameMode::RespawnPlayer(AController* Controller)
{
	if (!Controller)
	{
		return;
	}

	ASurvivalGameState* GS = GetWorld()->GetGameState<ASurvivalGameState>();
	if (GS && GS->bMatchOver)
	{
		return;
	}

	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}

	RestartPlayer(Controller);
}

void ATP_FirstPersonGameMode::EndMatch(ASurvivalPlayerState* Winner)
{
	ASurvivalGameState* GS = GetWorld()->GetGameState<ASurvivalGameState>();
	if (!GS || GS->bMatchOver)
	{
		return;
	}

	GS->bMatchOver = true;
	GS->WinnerName = Winner ? Winner->GetPlayerName() : FString(TEXT("Unknown"));

	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);

	// Freeze everyone for the victory screen.
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (ACharacter* C = *It)
		{
			if (UCharacterMovementComponent* Move = C->GetCharacterMovement())
			{
				Move->StopMovementImmediately();
				Move->DisableMovement();
			}
		}
	}
}
