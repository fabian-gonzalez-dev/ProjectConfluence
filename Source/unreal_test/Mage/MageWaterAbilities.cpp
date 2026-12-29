#include "MageWaterAbilities.h"
#include "MageCharacterBase.h"
#include "MageGeyser.h"
#include "MageStorm.h"
#include "MageWave.h"

AMageWaterBall::AMageWaterBall()
{
	Color = FLinearColor(0.02f, 0.25f, 1.0f);
}

UMageWaterBallAbility::UMageWaterBallAbility()
{
	ProjectileClass = AMageWaterBall::StaticClass();
}

void UMageWaveAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageWave>(Caster, GetLaunchTransform(Caster, AimPoint));
}

UMageGeyserAbility::UMageGeyserAbility()
{
	Damage = 40.0f;
}

void UMageGeyserAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageGeyser>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageDelugeAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageDeluge>(Caster, FTransform(FindFloor(AimPoint)));
}
