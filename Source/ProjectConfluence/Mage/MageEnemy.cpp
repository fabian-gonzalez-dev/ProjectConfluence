#include "MageEnemy.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageLoot.h"
#include "MagePets.h"
#include "MagePlayerState.h"
#include "MageVisuals.h"

AMageEnemy::AMageEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	bIsEnemy = true;
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	// Hangs from the (empty) character mesh because that is what the engine smooths on clients
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetMesh());
}

void AMageEnemy::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Body, Color);
}

EMagePetKind AMageEnemy::GetPet() const
{
	return EMagePetKind::Count;
}

void AMageEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && IsAlive())
	{
		if (AMageCharacter* Target = FindNearestPlayer())
		{
			bHasTarget = true;
			UpdateBehavior(Target);
		}
		else if (bHasTarget)
		{
			bHasTarget = false;
			OnTargetLost();
		}
	}
}

FVector AMageEnemy::GetFeetLocation() const
{
	return GetActorLocation() - FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

bool AMageEnemy::IsTouching(const AMageCharacterBase* Other) const
{
	const FVector Offset = Other->GetActorLocation() - GetActorLocation();
	return Offset.Size2D() <= GetSimpleCollisionRadius() + Other->GetSimpleCollisionRadius() + 15.0f && FMath::Abs(Offset.Z) <= 150.0f;
}

void AMageEnemy::TryContactAttack(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextAttackTime && IsTouching(Target))
	{
		NextAttackTime = Now + AttackInterval;
		MageCombat::ApplyDamage(this, Target, AttackDamage);
	}
}

AMageCharacter* AMageEnemy::FindNearestPlayer() const
{
	AMageCharacter* Nearest = nullptr;
	double NearestDistance = FMath::Square(SightRange);
	for (AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		const double Distance = FVector::DistSquared(Player->GetActorLocation(), GetActorLocation());
		if (Player->IsAlive() && Distance < NearestDistance)
		{
			Nearest = Player;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

void AMageEnemy::DropLoot(const AMageCharacter* Player) const
{
	const EMageRarity Rarity = MageItems::RollRarity(FMath::FRand(), LootMultiplier);
	if (Rarity != EMageRarity::Count)
	{
		DropItem(Player, Rarity);
	}
}

void AMageEnemy::DropItem(const AMageCharacter* Player, EMageRarity Rarity, const FVector& Offset) const
{
	APlayerController* Looter = Player->GetController<APlayerController>();
	if (!Looter)
	{
		return;
	}

	// Always of the lowest level: they are improved with resources
	FMageItem Item;
	Item.Rarity = Rarity;
	Item.Slot = static_cast<EMageItemSlot>(FMath::RandHelper(MageItems::SlotCount));
	Item.Level = 1;
	Item.Tier = Tier;
	AMageLoot::Drop(Looter, Item, GetFeetLocation() + Offset);
}

void AMageEnemy::OnDied()
{
	for (const AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		AMagePlayerState* State = Player->GetPlayerState<AMagePlayerState>();
		if (State && Player->IsAlive() && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= ExperienceRange)
		{
			DropLoot(Player);
			State->UnlockPet(GetPet());
			State->AddExperience(ExperienceReward, MaxPlayerLevel);
		}
	}

	// Not destroyed right away, so that clients receive the death
	SetLifeSpan(1.0f);
}
