#include "MageEnemy.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageLoot.h"
#include "MagePets.h"
#include "MagePlayerState.h"
#include "MageProjectile.h"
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
	for (UStaticMeshComponent* Part : Parts)
	{
		MageVisuals::SetColor(Part, GetPartColor(Part));
	}
}

void AMageEnemy::JoinZone(int32 InTier, int32 InMaxPlayerLevel)
{
	Tier = InTier;
	MaxPlayerLevel = InMaxPlayerLevel;

	const int32 Extra = Tier - 1;
	const float Health = InitialHealth * (1.0f + 0.5f * Extra);
	AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetMaxHealthAttribute(), Health);
	AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetHealthAttribute(), Health);
	DamageScale = 1.0f + 0.4f * Extra;
	// In the same proportion as what the levels of its zone take, so that each zone lasts about the same
	ExperienceReward *= 1 + 2 * Extra;
}

FLinearColor AMageEnemy::GetPartColor(const UStaticMeshComponent* Part) const
{
	const int32 Index = Parts.IndexOfByPredicate([Part](const UStaticMeshComponent* Each) { return Each == Part; });
	return PartColors.IsValidIndex(Index) ? PartColors[Index] : Color;
}

void AMageEnemy::AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale, const FLinearColor& PartColor,
	const FRotator& Rotation)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(GetMesh());
	Part->SetRelativeLocationAndRotation(Location, Rotation);
	Part->SetRelativeScale3D(Scale);
	MageVisuals::SetShape(Part, Shape);
	Parts.Add(Part);
	PartColors.Add(PartColor);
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

bool AMageEnemy::TryContactAttack(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextAttackTime || !IsTouching(Target))
	{
		return false;
	}
	NextAttackTime = Now + AttackInterval;
	MageCombat::ApplyDamage(this, Target, AttackDamage * DamageScale);
	return true;
}

bool AMageEnemy::Chase(AMageCharacter* Target)
{
	AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D());
	return TryContactAttack(Target);
}

void AMageEnemy::Throw(TSubclassOf<AMageProjectile> Kind, const FVector& Direction, float Damage)
{
	const FTransform Transform(Direction.Rotation(), GetActorLocation() + Direction * 50.0f);
	AMageProjectile* Projectile = GetWorld()->SpawnActorDeferred<AMageProjectile>(Kind, Transform, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Projectile->Damage = Damage * DamageScale;
	Projectile->FinishSpawning(Transform);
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
			State->AddGold(GetGoldReward());
		}
	}

	// Not destroyed right away, so that clients receive the death
	SetLifeSpan(1.0f);
}
