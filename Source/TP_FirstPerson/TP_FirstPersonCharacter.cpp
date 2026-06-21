// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - first person player implementation.

#include "TP_FirstPersonCharacter.h"
#include "TP_FirstPersonProjectile.h"
#include "HealthComponent.h"
#include "TP_FirstPersonGameMode.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ATP_FirstPersonCharacter

ATP_FirstPersonCharacter::ATP_FirstPersonCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// Create a CameraComponent
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	// Cinematic post-processing for a more polished look (bloom, AO, vignette, grade, grain).
	{
		FPostProcessSettings& PP = FirstPersonCameraComponent->PostProcessSettings;
		PP.bOverride_BloomIntensity = true;            PP.BloomIntensity = 1.2f;
		PP.bOverride_AmbientOcclusionIntensity = true; PP.AmbientOcclusionIntensity = 0.7f;
		PP.bOverride_VignetteIntensity = true;         PP.VignetteIntensity = 0.45f;
		PP.bOverride_SceneFringeIntensity = true;      PP.SceneFringeIntensity = 0.6f;
		PP.bOverride_FilmGrainIntensity = true;        PP.FilmGrainIntensity = 0.12f;
		PP.bOverride_ColorSaturation = true;           PP.ColorSaturation = FVector4(1.12f, 1.12f, 1.12f, 1.0f);
		PP.bOverride_ColorContrast = true;             PP.ColorContrast = FVector4(1.06f, 1.06f, 1.06f, 1.0f);
	}

	// Muzzle flash light (off by default; pulsed on fire).
	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(FirstPersonCameraComponent);
	MuzzleLight->SetRelativeLocation(FVector(40.f, 0.f, -8.f));
	MuzzleLight->SetLightColor(FLinearColor(1.0f, 0.75f, 0.35f));
	MuzzleLight->SetAttenuationRadius(350.f);
	MuzzleLight->SetIntensity(0.f);
	MuzzleLight->SetCastShadows(false);

	// First person arms: seen only by the owning player.
	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;
	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

	// Third-person body: visible to OTHER players so PvP targets can be seen and shot.
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetOwnerNoSee(true);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.85f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded()) { BodyMesh->SetStaticMesh(CylinderMesh.Object); }
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMat.Succeeded()) { BaseColorMaterial = ShapeMat.Object; }

	// Humanoid upgrade: third-person body becomes the Quinn mannequin (seen by OTHER players).
	// Falls back silently to the geometric body if the Mannequin content is not present.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> QuinnMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn.SKM_Quinn"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> QuinnAnim(TEXT("/Game/Characters/Mannequins/Animations/ABP_Quinn"));
	if (QuinnMesh.Succeeded() && QuinnAnim.Succeeded() && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(QuinnMesh.Object);
		GetMesh()->SetAnimInstanceClass(QuinnAnim.Class);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetOwnerNoSee(true);   // owner sees the first-person arms; others see this body
		GetMesh()->SetVisibility(true);
		BodyMesh->SetVisibility(false);
	}

	// Health
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->MaxHealth = 100.f;

	// Fire the self-sufficient C++ projectile (visible + replicated + deals damage); no content dependency.
	ProjectileClass = ATP_FirstPersonProjectile::StaticClass();

	// Fire input assets come from the First Person template content (resolved at CDO time).
	static ConstructorHelpers::FObjectFinder<UInputAction> ShootIA(TEXT("/Game/FirstPerson/Input/Actions/IA_Shoot.IA_Shoot"));
	if (ShootIA.Succeeded()) { FireAction = ShootIA.Object; }
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> WeaponIMC(TEXT("/Game/FirstPerson/Input/IMC_Weapons.IMC_Weapons"));
	if (WeaponIMC.Succeeded()) { FireMappingContext = WeaponIMC.Object; }
}

void ATP_FirstPersonCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = WalkSpeed;
	}

	// Build the tinted body material and apply the team colour.
	if (BaseColorMaterial && BodyMesh)
	{
		BodyMID = UMaterialInstanceDynamic::Create(BaseColorMaterial, this);
		if (BodyMID)
		{
			BodyMesh->SetMaterial(0, BodyMID);
		}
	}
	RefreshTeamColor();

	// Add the fire mapping context for the locally controlled player.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP))
			{
				if (FireMappingContext)
				{
					Subsystem->AddMappingContext(FireMappingContext, 1);
				}
			}
		}
	}

	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &ATP_FirstPersonCharacter::HandleDeath);
		HealthComponent->OnHealthChanged.AddDynamic(this, &ATP_FirstPersonCharacter::HandleHealthChanged);
	}
}

bool ATP_FirstPersonCharacter::IsAlive() const
{
	return HealthComponent && !HealthComponent->bIsDead;
}

//////////////////////////////////////////////////////////////////////////// Input

void ATP_FirstPersonCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATP_FirstPersonCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATP_FirstPersonCharacter::Look);

		// Firing
		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &ATP_FirstPersonCharacter::OnFirePressed);
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component!"), *GetNameSafe(this));
	}

	// Sprint via raw key (no extra input asset needed).
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ATP_FirstPersonCharacter::StartSprint);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ATP_FirstPersonCharacter::StopSprint);
}

void ATP_FirstPersonCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void ATP_FirstPersonCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void ATP_FirstPersonCharacter::OnFirePressed()
{
	if (!IsAlive())
	{
		return;
	}

	FRotator SpawnRotation = GetControlRotation();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			SpawnRotation = PC->PlayerCameraManager->GetCameraRotation();
		}
	}
	const FVector SpawnLocation = GetActorLocation() + SpawnRotation.RotateVector(MuzzleOffset);

	// Local cosmetic feedback.
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
	}
	if (FireAnimation && Mesh1P && Mesh1P->GetAnimInstance())
	{
		Mesh1P->GetAnimInstance()->Montage_Play(FireAnimation, 1.f);
	}
	if (MuzzleLight)
	{
		MuzzleLight->SetIntensity(5000.f);
		FTimerHandle FlashTimer;
		GetWorldTimerManager().SetTimer(FlashTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { if (MuzzleLight) { MuzzleLight->SetIntensity(0.f); } }), 0.045f, false);
	}

	// The server spawns the actual (replicated) projectile.
	Server_Fire(SpawnLocation, SpawnRotation);
}

void ATP_FirstPersonCharacter::Server_Fire_Implementation(FVector MuzzleLocation, FRotator MuzzleRotation)
{
	if (!IsAlive() || ProjectileClass == nullptr)
	{
		return;
	}

	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;

	World->SpawnActor<ATP_FirstPersonProjectile>(ProjectileClass, MuzzleLocation, MuzzleRotation, SpawnParams);
}

void ATP_FirstPersonCharacter::StartSprint()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = SprintSpeed;
	}
	Server_SetSprinting(true);
}

void ATP_FirstPersonCharacter::StopSprint()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = WalkSpeed;
	}
	Server_SetSprinting(false);
}

void ATP_FirstPersonCharacter::Server_SetSprinting_Implementation(bool bNewSprinting)
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = bNewSprinting ? SprintSpeed : WalkSpeed;
	}
}

void ATP_FirstPersonCharacter::Client_ConfirmHit_Implementation()
{
	if (GetWorld())
	{
		LastHitConfirmedTime = GetWorld()->GetTimeSeconds();
	}
}

void ATP_FirstPersonCharacter::HandleHealthChanged(UHealthComponent* HealthComp, float Health, float Delta, AController* InstigatedBy)
{
	if (Delta < 0.f && GetWorld())
	{
		LastDamagedTime = GetWorld()->GetTimeSeconds();
	}
}

void ATP_FirstPersonCharacter::HandleDeath(AActor* DeadActor, AController* Killer)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ATP_FirstPersonGameMode* GM = GetWorld()->GetAuthGameMode<ATP_FirstPersonGameMode>())
	{
		GM->NotifyActorKilled(this, Killer, this);
	}

	Multicast_OnDeath();
}

void ATP_FirstPersonCharacter::Multicast_OnDeath_Implementation()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Ragdoll the humanoid body during the death/respawn window.
	if (GetMesh() && GetMesh()->GetSkeletalMeshAsset())
	{
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		GetMesh()->SetAllBodiesSimulatePhysics(true);
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->WakeAllRigidBodies();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
}

void ATP_FirstPersonCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	RefreshTeamColor();
}

void ATP_FirstPersonCharacter::RefreshTeamColor()
{
	if (!BodyMID)
	{
		return;
	}

	int32 Id = 0;
	if (APlayerState* PS = GetPlayerState())
	{
		Id = PS->GetPlayerId();
	}

	static const FLinearColor Palette[4] = {
		FLinearColor(0.10f, 0.45f, 1.00f), // blue
		FLinearColor(0.10f, 0.90f, 0.35f), // green
		FLinearColor(1.00f, 0.80f, 0.10f), // yellow
		FLinearColor(0.80f, 0.25f, 1.00f)  // purple
	};
	BodyMID->SetVectorParameterValue(TEXT("Color"), Palette[FMath::Abs(Id) % 4]);
}
