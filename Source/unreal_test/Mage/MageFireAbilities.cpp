#include "MageFireAbilities.h"
#include "Engine/World.h"
#include "MageCharacterBase.h"
#include "MageFireZone.h"
#include "MageProjectile.h"
#include "MageTags.h"

UMageFireballAbility::UMageFireballAbility()
{
	ProjectileClass = AMageProjectile::StaticClass();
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
	const FTransform Transform(FindFloor(AimPoint));
	AMageFireZone* Zone = GetWorld()->SpawnActorDeferred<AMageFireZone>(AMageFireZone::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Zone->ExplosionDamage = Damage;
	Zone->FinishSpawning(Transform);
}
