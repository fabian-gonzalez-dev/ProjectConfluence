#include "MageBoss.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageItems.h"
#include "MageProjectile.h"
#include "MageSlam.h"

AMageBoss::AMageBoss()
{
	InitialHealth = 1500.0f;
	InitialMoveSpeed = 160.0f;
	AttackDamage = 15.0f;
	ExperienceReward = 200;
}

void AMageBoss::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (NextSpecialTime <= 0.0)
	{
		NextSpecialTime = Now + SpecialInterval * 0.5;
	}

	const float Life = GetAttributes()->GetHealth() / GetAttributes()->GetMaxHealth();
	if (Calls < 3 && Life <= 1.0f - 0.25f * (Calls + 1))
	{
		++Calls;
		CallMinions();
	}

	if (Now < RestEnd)
	{
		return;
	}
	if (Now >= NextSpecialTime && FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()) <= SpecialRange)
	{
		NextSpecialTime = Now + SpecialInterval;
		RestEnd = Now + SpecialAttack(Target);
		return;
	}
	Chase(Target);
}

float AMageBoss::JumpOn(const AMageCharacter* Target)
{
	// Lands exactly when the mark fills up
	FVector Point = Target->GetActorLocation();
	Point.Z = GetFeetLocation().Z + 5.0f;
	FVector Velocity = (Point - GetActorLocation()) / AMageSlam::Delay;
	Velocity.Z = -GetCharacterMovement()->GetGravityZ() * AMageSlam::Delay * 0.5f;
	LaunchCharacter(Velocity, true, true);
	MarkSlam(Point);
	return AMageSlam::Delay + 0.5f;
}

void AMageBoss::MarkSlam(const FVector& Point, float Radius)
{
	AMageSlam::Mark(this, FVector(Point.X, Point.Y, GetFeetLocation().Z + 5.0f), SlamDamage * DamageScale, Radius);
}

void AMageBoss::ThrowFan(TSubclassOf<AMageProjectile> Kind, const AMageCharacter* Target, int32 Amount, float DegreesBetween, float Damage)
{
	const FVector Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(Direction.Rotation());
	for (int32 Index = 0; Index < Amount; ++Index)
	{
		Throw(Kind, Direction.RotateAngleAxis((Index - (Amount - 1) * 0.5f) * DegreesBetween, FVector::UpVector), Damage);
	}
}

void AMageBoss::CallMinions()
{
	for (int32 Index = 0; Minion && Index < MinionsPerCall; ++Index)
	{
		const FVector Offset = FRotator(0.0f, 360.0f * Index / MinionsPerCall, 0.0f).Vector() * 200.0f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		if (AMageEnemy* Called = GetWorld()->SpawnActor<AMageEnemy>(Minion, GetActorLocation() + Offset, FRotator::ZeroRotator, Params))
		{
			Called->JoinZone(Tier, MaxPlayerLevel);
			Minions.Add(Called);
		}
	}
}

void AMageBoss::RemoveMinions()
{
	for (AMageEnemy* Called : Minions)
	{
		if (IsValid(Called))
		{
			Called->Destroy();
		}
	}
	Minions.Reset();
}

void AMageBoss::OnTargetLost()
{
	// The fight starts over, so it cannot be worn down between deaths
	MageCombat::HealFully(this);
	RemoveMinions();
	Calls = 0;
	NextSpecialTime = 0.0;
}

void AMageBoss::DropLoot(const AMageCharacter* Player) const
{
	for (int32 Index = 0; Index < PiecesPerPlayer; ++Index)
	{
		DropItem(Player, MageItems::GetBossRarity(), FRotator(0.0f, 360.0f * Index / PiecesPerPlayer, 0.0f).Vector() * 130.0f);
	}
}

void AMageBoss::OnDied()
{
	Super::OnDied();

	RemoveMinions();
}
