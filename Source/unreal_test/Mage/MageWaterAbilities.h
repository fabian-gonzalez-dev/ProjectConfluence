#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageWaterAbilities.generated.h"

/** Water projectile: also slows the enemy it hits */
UCLASS()
class AMageWaterJet : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageWaterJet();
protected:
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlowMultiplier = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlowDuration = 1.5f;
};

/** Water basic: a jet that slows */
UCLASS()
class UMageWaterJetAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageWaterJetAbility();
};

/** Water special: a wave that advances from the caster and pushes enemies away */
UCLASS()
class UMageWaveAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageWaveAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
