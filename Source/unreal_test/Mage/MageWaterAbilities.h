#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageWaterAbilities.generated.h"

/** Water projectile */
UCLASS()
class AMageWaterBall : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageWaterBall();
};

/** Throws a water ball */
UCLASS()
class UMageWaterBallAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageWaterBallAbility();
};

/** A wave that advances from the caster and pushes enemies away */
UCLASS()
class UMageWaveAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A geyser at the aimed point, which bursts after a moment */
UCLASS()
class UMageGeyserAbility : public UMageAreaAbility
{
	GENERATED_BODY()
public:
	UMageGeyserAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Rain on the aimed area */
UCLASS()
class UMageDelugeAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
