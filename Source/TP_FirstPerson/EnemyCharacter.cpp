// Arena Deathmatch - networked melee enemy that chases and attacks players.

#include "EnemyCharacter.h"
#include "HealthComponent.h"
#include "EnemyAIController.h"
#include "TP_FirstPersonGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"

static const FLinearColor EnemyBaseColor = FLinearColor(0.85f, 0.06f, 0.06f);

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 90.f);

	// Spawned enemies auto-possess our chase/attack AI controller.
	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->RotationRate = FRotator(0.f, 540.f, 0.f);
		Move->MaxWalkSpeed = 340.f;
	}

	// The inherited skeletal mesh is empty in the baseline; we draw a static body instead.
	if (GetMesh())
	{
		GetMesh()->SetVisibility(false);
	}

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetRelativeScale3D(FVector(0.9f, 0.9f, 1.7f));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetCapsuleComponent());
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	HeadMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.55f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (CylinderMesh.Succeeded()) { BodyMesh->SetStaticMesh(CylinderMesh.Object); }
	if (SphereMesh.Succeeded()) { HeadMesh->SetStaticMesh(SphereMesh.Object); }
	if (ShapeMat.Succeeded()) { BaseColorMaterial = ShapeMat.Object; }

	// Humanoid upgrade: if the Third Person Mannequin content is present, use Manny + walk anim.
	// Falls back silently to the geometric body if the assets are not found.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> MannyAnim(TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny"));
	if (MannyMesh.Succeeded() && MannyAnim.Succeeded() && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(MannyMesh.Object);
		GetMesh()->SetAnimInstanceClass(MannyAnim.Class);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetVisibility(true);
		BodyMesh->SetVisibility(false);
		HeadMesh->SetVisibility(false);
	}

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->MaxHealth = 50.f;

	bReplicates = true;
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (BaseColorMaterial)
	{
		BodyMID = UMaterialInstanceDynamic::Create(BaseColorMaterial, this);
		if (BodyMID)
		{
			BodyMesh->SetMaterial(0, BodyMID);
			HeadMesh->SetMaterial(0, BodyMID);
		}
	}
	ApplyBodyColor(EnemyBaseColor);

	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &AEnemyCharacter::HandleDeath);
		HealthComponent->OnHealthChanged.AddDynamic(this, &AEnemyCharacter::HandleHealthChanged);
	}

	// Per-enemy speed variety (server authoritative, replicates via movement).
	if (HasAuthority() && GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = FMath::FRandRange(290.f, 430.f);
	}
}

bool AEnemyCharacter::IsAlive() const
{
	return HealthComponent && !HealthComponent->bIsDead;
}

void AEnemyCharacter::TryMeleeAttack(AActor* Target)
{
	if (!HasAuthority() || !IsAlive() || !Target)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastAttackTime < AttackCooldown)
	{
		return;
	}
	LastAttackTime = Now;

	Multicast_PlayAttack();

	// Confirm the target is still within reach before dealing damage.
	const float Reach = AttackRange + 40.f;
	if (FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) <= Reach * Reach)
	{
		UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
}

void AEnemyCharacter::HandleDeath(AActor* DeadActor, AController* Killer)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ATP_FirstPersonGameMode* GM = GetWorld()->GetAuthGameMode<ATP_FirstPersonGameMode>())
	{
		GM->NotifyActorKilled(this, Killer, this);
	}

	// Stop the AI thinking/moving.
	if (AController* C = GetController())
	{
		C->UnPossess();
	}

	Multicast_PlayDeath();
	SetLifeSpan(3.0f);
}

void AEnemyCharacter::HandleHealthChanged(UHealthComponent* HealthComp, float HealthVal, float Delta, AController* InstigatedBy)
{
	if (Delta < 0.f && HasAuthority() && IsAlive())
	{
		Multicast_PlayHitReact();
	}
}

void AEnemyCharacter::Multicast_PlayHitReact_Implementation()
{
	ApplyBodyColor(FLinearColor::White);
	FTimerHandle Tmp;
	GetWorldTimerManager().SetTimer(Tmp, FTimerDelegate::CreateWeakLambda(this, [this]() { if (IsAlive()) { ApplyBodyColor(EnemyBaseColor); } }), 0.08f, false);
}

void AEnemyCharacter::Multicast_PlayAttack_Implementation()
{
	ApplyBodyColor(FLinearColor(1.f, 0.5f, 0.f));
	FTimerHandle Tmp;
	GetWorldTimerManager().SetTimer(Tmp, FTimerDelegate::CreateWeakLambda(this, [this]() { if (IsAlive()) { ApplyBodyColor(EnemyBaseColor); } }), 0.12f, false);
}

void AEnemyCharacter::Multicast_PlayDeath_Implementation()
{
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}

	if (GetMesh() && GetMesh()->GetSkeletalMeshAsset())
	{
		// Humanoid: ragdoll the body for a satisfying death.
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		GetMesh()->SetAllBodiesSimulatePhysics(true);
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->WakeAllRigidBodies();
	}
	else
	{
		// Geometric fallback: hide the head and go dark.
		if (HeadMesh) { HeadMesh->SetVisibility(false); }
		ApplyBodyColor(FLinearColor(0.04f, 0.04f, 0.04f));
	}
}

void AEnemyCharacter::ApplyBodyColor(const FLinearColor& Color)
{
	if (BodyMID)
	{
		BodyMID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
