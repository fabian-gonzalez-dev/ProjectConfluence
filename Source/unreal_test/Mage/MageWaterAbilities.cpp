#include "MageWaterAbilities.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageTags.h"
#include "MageWave.h"

AMageWaterJet::AMageWaterJet()
{
	Color = FLinearColor(0.02f, 0.25f, 1.0f);
}

void AMageWaterJet::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplySlow(Caster, Enemy, SlowMultiplier, SlowDuration);
}

UMageWaterJetAbility::UMageWaterJetAbility()
{
	ProjectileClass = AMageWaterJet::StaticClass();
}

UMageWaveAbility::UMageWaveAbility()
{
	Cooldown = 5.0f;
	Damage = 15.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Special);
}

void UMageWaveAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	const FTransform Transform = GetLaunchTransform(Caster, AimPoint);
	AMageWave* Wave = GetWorld()->SpawnActorDeferred<AMageWave>(AMageWave::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Wave->Damage = Damage;
	Wave->FinishSpawning(Transform);
}
