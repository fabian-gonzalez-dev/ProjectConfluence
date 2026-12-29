#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageFireAbilities.generated.h"

/** Fire basic: a fireball that damages the first enemy it touches */
UCLASS()
class UMageFireballAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageFireballAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Fire special: an explosion at the aimed point that leaves the ground burning */
UCLASS()
class UMageFireExplosionAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageFireExplosionAbility();
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
