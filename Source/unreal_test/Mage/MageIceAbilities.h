#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageIceAbilities.generated.h"

/** Ice projectile: as fast as the one of the wind */
UCLASS()
class AMageIceLance : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageIceLance();
};

/** Throws a lance */
UCLASS()
class UMageIceLanceAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageIceLanceAbility();
};

/** A front of ice crystals that advances along the ground */
UCLASS()
class UMageFrostWaveAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Crystals that come out of the ground at the aimed point */
UCLASS()
class UMageIceBurstAbility : public UMageAreaAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A snowstorm at the aimed point */
UCLASS()
class UMageBlizzardAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
