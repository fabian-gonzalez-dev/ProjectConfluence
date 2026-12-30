#include "MageKingSlime.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageItems.h"
#include "MagePets.h"
#include "MageSlam.h"
#include "MageVisuals.h"

AMageSmallSlime::AMageSmallSlime()
{
	InitialHealth = 20.0f;
	InitialMoveSpeed = 300.0f;
	AttackDamage = 5.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	Color = FLinearColor(0.25f, 0.85f, 0.2f);

	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -6.0f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.42f));
}

AMageKingSlime::AMageKingSlime()
{
	InitialHealth = 1500.0f;
	InitialMoveSpeed = 160.0f;
	AttackDamage = 15.0f;
	ExperienceReward = 200;
	Color = FLinearColor(0.04f, 0.45f, 0.12f);

	GetCapsuleComponent()->InitCapsuleSize(110.0f, 110.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -20.0f));
	Body->SetRelativeScale3D(FVector(2.6f, 2.6f, 1.8f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));

	for (int32 Index = 0; Index < 6; ++Index)
	{
		UStaticMeshComponent* Point = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Crown%d"), Index));
		Point->SetupAttachment(GetMesh());
		Point->SetRelativeLocation(FRotator(0.0f, Index * 60.0f, 0.0f).Vector() * 45.0f + FVector(0.0f, 0.0f, 85.0f));
		Point->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.6f));
		MageVisuals::SetShape(Point, TEXT("/Engine/BasicShapes/Cone"));
		Crown.Add(Point);
	}
}

void AMageKingSlime::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Point : Crown)
	{
		MageVisuals::SetColor(Point, GetPartColor(Point));
	}
}

EMagePetKind AMageKingSlime::GetPet() const
{
	return EMagePetKind::KingSlime;
}

FLinearColor AMageKingSlime::GetPartColor(const UStaticMeshComponent* Part) const
{
	return Part == Body ? Color : FLinearColor(1.0f, 0.6f, 0.05f);
}

void AMageKingSlime::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (NextJumpTime <= 0.0)
	{
		NextJumpTime = Now + JumpInterval * 0.5;
	}

	const float Life = GetAttributes()->GetHealth() / GetAttributes()->GetMaxHealth();
	if (Calls < 3 && Life <= 1.0f - 0.25f * (Calls + 1))
	{
		++Calls;
		CallSlimes();
	}

	if (Now < RestEnd)
	{
		return;
	}
	if (Now >= NextJumpTime && FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()) <= JumpRange)
	{
		Jump(Target);
		return;
	}
	AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D());
	TryContactAttack(Target);
}

void AMageKingSlime::Jump(const AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	NextJumpTime = Now + JumpInterval;
	RestEnd = Now + AMageSlam::Delay + 0.5;

	// Lands exactly when the mark fills up
	FVector Point = Target->GetActorLocation();
	Point.Z = GetActorLocation().Z - GetSimpleCollisionHalfHeight() + 5.0f;
	FVector Velocity = (Point - GetActorLocation()) / AMageSlam::Delay;
	Velocity.Z = -GetCharacterMovement()->GetGravityZ() * AMageSlam::Delay * 0.5f;
	LaunchCharacter(Velocity, true, true);

	FActorSpawnParameters Params;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<AMageSlam>(Point, FRotator::ZeroRotator, Params);
}

void AMageKingSlime::CallSlimes()
{
	for (int32 Index = 0; Index < SlimesPerCall; ++Index)
	{
		const FVector Offset = FRotator(0.0f, 360.0f * Index / SlimesPerCall, 0.0f).Vector() * 200.0f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		if (AMageSmallSlime* Slime = GetWorld()->SpawnActor<AMageSmallSlime>(GetActorLocation() + Offset, FRotator::ZeroRotator, Params))
		{
			Slime->MaxPlayerLevel = MaxPlayerLevel;
			Slime->Tier = Tier;
			Slimes.Add(Slime);
		}
	}
}

void AMageKingSlime::RemoveSlimes()
{
	for (AMageSmallSlime* Slime : Slimes)
	{
		if (IsValid(Slime))
		{
			Slime->Destroy();
		}
	}
	Slimes.Reset();
}

void AMageKingSlime::OnTargetLost()
{
	// The fight starts over, so it cannot be worn down between deaths
	MageCombat::HealFully(this);
	RemoveSlimes();
	Calls = 0;
	NextJumpTime = 0.0;
}

void AMageKingSlime::DropLoot(const AMageCharacter* Player) const
{
	for (int32 Index = 0; Index < PiecesPerPlayer; ++Index)
	{
		DropItem(Player, EMageRarity::Uncommon, FRotator(0.0f, 360.0f * Index / PiecesPerPlayer, 0.0f).Vector() * 130.0f);
	}
}

void AMageKingSlime::OnDied()
{
	Super::OnDied();

	RemoveSlimes();
}
