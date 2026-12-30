#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageFireAbilities.generated.h"

/** A fireball */
UCLASS()
class UMageFireballAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageFireballAbility();
};

/** A wall of flames that advances along the ground */
UCLASS()
class UMageFlameWaveAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** An explosion at the aimed point that leaves the ground burning */
UCLASS()
class UMageFireExplosionAbility : public UMageAreaAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Meteors on the aimed area */
UCLASS()
class UMageMeteorShowerAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
