// Arena Deathmatch - lightweight chase/attack AI (timer-driven, no Behavior Tree assets).

#include "EnemyAIController.h"
#include "EnemyCharacter.h"
#include "TP_FirstPersonCharacter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AEnemyAIController::AEnemyAIController()
{
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &AEnemyAIController::Think, ThinkInterval, true);
}

void AEnemyAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimerHandle);
	Super::OnUnPossess();
}

void AEnemyAIController::Think()
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn());
	if (!Enemy || !Enemy->IsAlive())
	{
		return;
	}

	AActor* Target = FindNearestPlayer();
	if (!Target)
	{
		StopMovement();
		return;
	}

	const float Dist = FVector::Dist(Enemy->GetActorLocation(), Target->GetActorLocation());
	if (Dist <= Enemy->GetAttackRange())
	{
		StopMovement();

		// Face the target before striking.
		FVector Dir = Target->GetActorLocation() - Enemy->GetActorLocation();
		Dir.Z = 0.f;
		if (!Dir.IsNearlyZero())
		{
			Enemy->SetActorRotation(Dir.Rotation());
		}

		Enemy->TryMeleeAttack(Target);
	}
	else
	{
		MoveToActor(Target, Enemy->GetAttackRange() * 0.8f);
	}
}

AActor* AEnemyAIController::FindNearestPlayer() const
{
	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	const FVector From = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;

	for (TActorIterator<ATP_FirstPersonCharacter> It(GetWorld()); It; ++It)
	{
		ATP_FirstPersonCharacter* Player = *It;
		if (!Player || !Player->IsAlive())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(From, Player->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Player;
		}
	}

	return Best;
}
