#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageWaterAbilities.generated.h"

/** Water projectile: also slows the enemy it hits */
UCLASS()
class AMageWaterBall : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageWaterBall();
protected:
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlowMultiplier = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlowDuration = 1.5f;
};

/** A water ball that slows */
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

/** Rain on the aimed area */
UCLASS()
class UMageDelugeAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
