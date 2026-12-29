#include "MageWaterAbilities.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageStorm.h"
#include "MageWave.h"

AMageWaterBall::AMageWaterBall()
{
	Color = FLinearColor(0.02f, 0.25f, 1.0f);
}

void AMageWaterBall::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplySlow(Caster, Enemy, SlowMultiplier, SlowDuration);
}

UMageWaterBallAbility::UMageWaterBallAbility()
{
	ProjectileClass = AMageWaterBall::StaticClass();
}

void UMageWaveAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageWave>(Caster, GetLaunchTransform(Caster, AimPoint));
}

void UMageDelugeAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageDeluge>(Caster, FTransform(FindFloor(AimPoint)));
}
