// Arena Deathmatch - reusable replicated health/damage component.

#include "HealthComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	bIsDead = false;

	// Damage is authoritative: only the server listens for and applies damage.
	if (GetOwnerRole() == ROLE_Authority)
	{
		if (AActor* MyOwner = GetOwner())
		{
			MyOwner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleTakeAnyDamage);
		}
	}
}

void UHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || bIsDead)
	{
		return;
	}

	Health = FMath::Clamp(Health - Damage, 0.f, MaxHealth);

	// Tell the local (server) listeners immediately; clients react through OnRep_Health.
	OnHealthChanged.Broadcast(this, Health, -Damage, InstigatedBy);

	if (Health <= 0.f)
	{
		bIsDead = true;
		OnDeath.Broadcast(GetOwner(), InstigatedBy);
	}
}

void UHealthComponent::Heal(float Amount)
{
	if (Amount <= 0.f || bIsDead)
	{
		return;
	}

	Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(this, Health, Amount, nullptr);
}

void UHealthComponent::OnRep_Health(float OldHealth)
{
	const float Delta = Health - OldHealth;
	OnHealthChanged.Broadcast(this, Health, Delta, nullptr);
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHealthComponent, Health);
}
