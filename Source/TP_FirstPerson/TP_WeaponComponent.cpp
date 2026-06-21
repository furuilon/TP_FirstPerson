// Copyright Epic Games, Inc. All Rights Reserved.
// Arena Deathmatch note:
//   In this project the PLAYER CHARACTER owns firing (server-authoritative, replicated).
//   The original rifle pickup still attaches a visible weapon mesh, but it must NOT bind
//   the fire input itself (that would double-fire and spawn a non-replicated projectile).
//   AttachWeapon therefore only does the cosmetic attach; firing flows through the character.

#include "TP_WeaponComponent.h"
#include "TP_FirstPersonCharacter.h"
#include "TP_FirstPersonProjectile.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimInstance.h"
#include "Engine/World.h"

// Sets default values for this component's properties
UTP_WeaponComponent::UTP_WeaponComponent()
{
	// Default offset from the character location for projectiles to spawn
	MuzzleOffset = FVector(100.0f, 0.0f, 10.0f);
}

void UTP_WeaponComponent::Fire()
{
	// Firing is handled by ATP_FirstPersonCharacter (server RPC + replicated projectile).
	// Kept here for Blueprint compatibility but intentionally does nothing.
}

bool UTP_WeaponComponent::AttachWeapon(ATP_FirstPersonCharacter* TargetCharacter)
{
	Character = TargetCharacter;

	// Check that the character is valid, and has no weapon component yet
	if (Character == nullptr || Character->GetInstanceComponents().FindItemByClass<UTP_WeaponComponent>())
	{
		return false;
	}

	// Attach the weapon to the First Person Character (cosmetic only).
	FAttachmentTransformRules AttachmentRules(EAttachmentRule::SnapToTarget, true);
	AttachToComponent(Character->GetMesh1P(), AttachmentRules, FName(TEXT("GripPoint")));

	// add the weapon as an instance component to the character
	Character->AddInstanceComponent(this);

	// NOTE: Deliberately NOT binding fire input here - the character drives firing.
	return true;
}

void UTP_WeaponComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Nothing to tear down: this component no longer owns any input mapping.
}
