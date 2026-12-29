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

/** Throws a rock */
UCLASS()
class UMageRockAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageRockAbility();
};

/** A boulder that rolls through enemies */
UCLASS()
class UMageBoulderAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Spikes around the caster that hold enemies */
UCLASS()
class UMageSpikesAbility : public UMageAreaAbility
{
	GENERATED_BODY()
public:
	UMageSpikesAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** An earthquake around the caster */
UCLASS()
class UMageEarthquakeAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
