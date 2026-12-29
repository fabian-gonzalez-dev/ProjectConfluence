#include "MageFireAbilities.h"
#include "Engine/World.h"
#include "MageCharacterBase.h"
#include "MageFireZone.h"
#include "MageProjectile.h"
#include "MageTags.h"

UMageFireballAbility::UMageFireballAbility()
{
	// Damage and cooldown are shared by the basic of every class
}

void UMageFireballAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	FVector Direction = (AimPoint - Caster->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Caster->GetActorForwardVector();
	}

	// Fired below chest height so that it also hits small monsters
	const FVector Location = Caster->GetActorLocation() + Direction * 60.0f - FVector(0.0f, 0.0f, 40.0f);
	const FTransform Transform(Direction.Rotation(), Location);

	AMageProjectile* Projectile = GetWorld()->SpawnActorDeferred<AMageProjectile>(AMageProjectile::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Projectile->Damage = Damage;
	Projectile->FinishSpawning(Transform);
}

UMageFireExplosionAbility::UMageFireExplosionAbility()
{
	Cooldown = 5.0f;
	Damage = 30.0f;
	MaxRange = 1000.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Special);
}

void UMageFireExplosionAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	// Drop the aimed point to the floor
	FVector Location = AimPoint;
	FHitResult Hit;
	const FCollisionObjectQueryParams Floor(ECC_WorldStatic);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, AimPoint, AimPoint - FVector(0.0f, 0.0f, 1000.0f), Floor))
	{
		Location = Hit.ImpactPoint;
	}

	const FTransform Transform(Location);
	AMageFireZone* Zone = GetWorld()->SpawnActorDeferred<AMageFireZone>(AMageFireZone::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Zone->ExplosionDamage = Damage;
	Zone->FinishSpawning(Transform);
}
