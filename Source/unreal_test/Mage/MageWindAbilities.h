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

/** Wind basic: throws a blade */
UCLASS()
class UMageWindBladeAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageWindBladeAbility();
};

/** Wind special: a tornado at the aimed point that gathers enemies */
UCLASS()
class UMageTornadoAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageTornadoAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
