#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageEarthAbilities.generated.h"

/** Earth projectile */
UCLASS()
class AMageRock : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageRock();
};

/** Earth basic: throws a rock */
UCLASS()
class UMageRockAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageRockAbility();
};

/** Earth special: an earthquake around the caster */
UCLASS()
class UMageQuakeAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageQuakeAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
