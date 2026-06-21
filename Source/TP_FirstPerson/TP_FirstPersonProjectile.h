// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - replicated, damage-dealing projectile.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TP_FirstPersonProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

UCLASS(config=Game)
class ATP_FirstPersonProjectile : public AActor
{
	GENERATED_BODY()

	/** Sphere collision component */
	UPROPERTY(VisibleDefaultsOnly, Category=Projectile)
	USphereComponent* CollisionComp;

	/** Projectile movement component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Movement, meta=(AllowPrivateAccess="true"))
	UProjectileMovementComponent* ProjectileMovement;

	/** Visible projectile body (so the shot is seen by everyone). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Projectile, meta=(AllowPrivateAccess="true"))
	UStaticMeshComponent* MeshComp;

	/** Glow so the shot reads as a tracer. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Projectile, meta=(AllowPrivateAccess="true"))
	UPointLightComponent* TracerLight;

public:
	ATP_FirstPersonProjectile();

	/** Damage dealt to a target carrying a UHealthComponent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=Combat)
	float Damage = 25.f;

	/** called when projectile hits something */
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	USphereComponent* GetCollisionComp() const { return CollisionComp; }
	UProjectileMovementComponent* GetProjectileMovement() const { return ProjectileMovement; }

protected:
	virtual void BeginPlay() override;

	/** Parent material (BasicShapeMaterial) for the tinted projectile. */
	UPROPERTY()
	UMaterialInterface* ProjectileMaterial = nullptr;
};
