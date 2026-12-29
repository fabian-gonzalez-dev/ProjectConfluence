#include "MageFireAbilities.h"
#include "MageCharacterBase.h"
#include "MageFireZone.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"

UMageFireballAbility::UMageFireballAbility()
{
	ProjectileClass = AMageProjectile::StaticClass();
}

void UMageBigFireballAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageBigFireball>(Caster, GetLaunchTransform(Caster, AimPoint));
}

UMageFireExplosionAbility::UMageFireExplosionAbility()
{
	Damage = 30.0f;
}

void UMageFireExplosionAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageFireZone>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageMeteorShowerAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageMeteorShower>(Caster, FTransform(FindFloor(AimPoint)));
}
