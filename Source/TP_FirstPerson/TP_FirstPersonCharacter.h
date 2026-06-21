// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch - first person player: networked health, server-authoritative firing, sprint, PvP.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "TP_FirstPersonCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UHealthComponent;
class UPointLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USoundBase;
class UAnimMontage;
class ATP_FirstPersonProjectile;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class ATP_FirstPersonCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: 1st person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category=Mesh, meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* Mesh1P;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

public:
	ATP_FirstPersonCharacter();

protected:
	virtual void BeginPlay() override;

public:
	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction* LookAction;

	// ----------------------- Arena Deathmatch additions -----------------------

	/** Third-person body, visible to OTHER players only (the owner sees the arms). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Mesh)
	UStaticMeshComponent* BodyMesh;

	/** Replicated health/damage. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Health)
	UHealthComponent* HealthComponent;

	/** Brief muzzle flash light when firing (local cosmetic). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Effects)
	UPointLightComponent* MuzzleLight;

	/** Fire input (left mouse, from IMC_Weapons / IA_Shoot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputAction* FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputMappingContext* FireMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputAction* SprintAction;

	/** Projectile spawned when firing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Weapon)
	TSubclassOf<ATP_FirstPersonProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
	USoundBase* FireSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
	UAnimMontage* FireAnimation;

	UPROPERTY(EditAnywhere, Category = Weapon)
	FVector MuzzleOffset = FVector(100.f, 0.f, 10.f);

	UPROPERTY(EditAnywhere, Category = Movement)
	float WalkSpeed = 600.f;

	UPROPERTY(EditAnywhere, Category = Movement)
	float SprintSpeed = 1000.f;

	/** World time of the last confirmed hit / last damage taken (read by the HUD). */
	UPROPERTY(BlueprintReadOnly, Category = Combat)
	float LastHitConfirmedTime = -100.f;

	UPROPERTY(BlueprintReadOnly, Category = Combat)
	float LastDamagedTime = -100.f;

	UFUNCTION(BlueprintPure, Category = Health)
	bool IsAlive() const;

	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** Called on the server by a projectile to flash the shooter's hit marker. */
	UFUNCTION(Client, Reliable)
	void Client_ConfirmHit();

	/** Returns Mesh1P subobject **/
	USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }
	/** Returns FirstPersonCameraComponent subobject **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

protected:
	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	/** Fire input (owning client). */
	void OnFirePressed();

	void StartSprint();
	void StopSprint();

	UFUNCTION(Server, Reliable)
	void Server_Fire(FVector MuzzleLocation, FRotator MuzzleRotation);

	UFUNCTION(Server, Reliable)
	void Server_SetSprinting(bool bNewSprinting);

	UFUNCTION()
	void HandleDeath(AActor* DeadActor, AController* Killer);

	UFUNCTION()
	void HandleHealthChanged(UHealthComponent* HealthComp, float Health, float Delta, AController* InstigatedBy);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnDeath();

	virtual void OnRep_PlayerState() override;

	// APawn interface
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	// End of APawn interface

	void RefreshTeamColor();

	UPROPERTY()
	UMaterialInterface* BaseColorMaterial = nullptr;

	UPROPERTY(Transient)
	UMaterialInstanceDynamic* BodyMID = nullptr;
};
