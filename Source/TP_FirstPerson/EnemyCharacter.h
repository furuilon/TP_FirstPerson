// Arena Deathmatch - networked melee enemy that chases and attacks players.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class UHealthComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class TP_FIRSTPERSON_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	/** Score awarded to the player who kills this enemy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	int32 ScoreValue = 10;

	/** Distance at which the enemy can melee its target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	float AttackRange = 160.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	float AttackDamage = 12.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	float AttackCooldown = 1.2f;

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsAlive() const;

	UFUNCTION(BlueprintPure, Category = "Enemy")
	float GetAttackRange() const { return AttackRange; }

	/** Server-side: attempt a melee strike against Target (respects cooldown). */
	void TryMeleeAttack(AActor* Target);

protected:
	virtual void BeginPlay() override;

	/** Capsule-attached static body so the enemy is always visible even without imported art. */
	UPROPERTY(VisibleAnywhere, Category = "Enemy")
	UStaticMeshComponent* BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Enemy")
	UStaticMeshComponent* HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Enemy")
	UHealthComponent* HealthComponent;

	/** Parent material (BasicShapeMaterial) used to build the dynamic tinted material. */
	UPROPERTY()
	UMaterialInterface* BaseColorMaterial = nullptr;

	UPROPERTY(Transient)
	UMaterialInstanceDynamic* BodyMID = nullptr;

	float LastAttackTime = -100.f;

	UFUNCTION()
	void HandleDeath(AActor* DeadActor, AController* Killer);

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComp, float Health, float Delta, AController* InstigatedBy);

	/** Cosmetic feedback played on every client. */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayHitReact();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayDeath();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayAttack();

	void ApplyBodyColor(const FLinearColor& Color);
};
