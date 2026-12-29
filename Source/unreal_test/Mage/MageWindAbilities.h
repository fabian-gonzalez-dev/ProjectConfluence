#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageWindAbilities.generated.h"

/** Wind projectile: flies faster than the others */
UCLASS()
class AMageWindBlade : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageWindBlade();
};

/** Throws a blade */
UCLASS()
class UMageWindBladeAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageWindBladeAbility();
};

/** A short cone that pushes everyone in front */
UCLASS()
class UMageGustAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A tornado at the aimed point that gathers enemies */
UCLASS()
class UMageTornadoAbility : public UMageAreaAbility
{
	GENERATED_BODY()
public:
	UMageTornadoAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A hurricane that moves with the caster */
UCLASS()
class UMageHurricaneAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
