// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - replicated, damage-dealing projectile.

#include "TP_FirstPersonProjectile.h"
#include "TP_FirstPersonCharacter.h"
#include "HealthComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ATP_FirstPersonProjectile::ATP_FirstPersonProjectile()
{
	// Use a sphere as a simple collision representation
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	CollisionComp->InitSphereRadius(8.0f);
	CollisionComp->BodyInstance.SetCollisionProfileName("Projectile");
	CollisionComp->OnComponentHit.AddDynamic(this, &ATP_FirstPersonProjectile::OnHit);		// set up a notification for when this component hits something blocking

	// Players can't walk on it
	CollisionComp->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
	CollisionComp->CanCharacterStepUpOn = ECB_No;

	// Set as root component
	RootComponent = CollisionComp;

	// Visible body
	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(CollisionComp);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComp->SetRelativeScale3D(FVector(0.18f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded()) { MeshComp->SetStaticMesh(SphereMesh.Object); }
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMat.Succeeded()) { ProjectileMaterial = ShapeMat.Object; MeshComp->SetMaterial(0, ShapeMat.Object); }

	// Glowing tracer light.
	TracerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TracerLight"));
	TracerLight->SetupAttachment(CollisionComp);
	TracerLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.15f));
	TracerLight->SetIntensity(2200.f);
	TracerLight->SetAttenuationRadius(450.f);
	TracerLight->SetCastShadows(false);

	// Use a ProjectileMovementComponent to govern this projectile's movement
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileComp"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->InitialSpeed = 6000.f;
	ProjectileMovement->MaxSpeed = 6000.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.f;

	// Die after 3 seconds by default
	InitialLifeSpan = 3.0f;

	// Replicate so every client sees the shot travel and disappear.
	bReplicates = true;
	SetReplicateMovement(true);
}

void ATP_FirstPersonProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (ProjectileMaterial && MeshComp)
	{
		if (UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(0, ProjectileMaterial))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.85f, 0.05f));
		}
	}
}

void ATP_FirstPersonProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Never collide with whoever fired this projectile.
	if (OtherActor == GetInstigator())
	{
		return;
	}

	// Keep the template behaviour of pushing physics props around.
	if ((OtherActor != nullptr) && (OtherActor != this) && (OtherComp != nullptr) && OtherComp->IsSimulatingPhysics())
	{
		OtherComp->AddImpulseAtLocation(GetVelocity() * 100.0f, GetActorLocation());
	}

	// Damage is applied on the server only.
	if (HasAuthority())
	{
		if (OtherActor)
		{
			if (UHealthComponent* TargetHealth = OtherActor->FindComponentByClass<UHealthComponent>())
			{
				UGameplayStatics::ApplyPointDamage(OtherActor, Damage, GetVelocity().GetSafeNormal(), Hit, GetInstigatorController(), this, UDamageType::StaticClass());

				// Confirm the hit to the shooter so their HUD can show a hit marker.
				if (ATP_FirstPersonCharacter* Shooter = Cast<ATP_FirstPersonCharacter>(GetInstigator()))
				{
					Shooter->Client_ConfirmHit();
				}
			}
		}

		Destroy();
	}
}
