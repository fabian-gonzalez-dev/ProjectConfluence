#pragma once

#include "CoreMinimal.h"
#include "MageAnimals.h"
#include "MageBoss.h"
#include "MageGoblin.h"
#include "MageGolem.h"
#include "MageHuntingZone.h"
#include "MageSlime.h"
#include "MageVolcano.generated.h"

/** Slime that sets on fire whoever it touches */
UCLASS()
class AMageMagmaSlime : public AMageSlime
{
	GENERATED_BODY()

public:

	AMageMagmaSlime();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;
};

/** Weak, comes with the lord */
UCLASS()
class AMageEmber : public AMageMagmaSlime
{
	GENERATED_BODY()

public:

	AMageEmber();
};

/** Sets on fire whoever it hits */
UCLASS()
class AMageImpFire : public AMageGoblinStone
{
	GENERATED_BODY()

public:

	AMageImpFire();

protected:

	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;
};

/** Like a goblin, only that it is faster and throws fire */
UCLASS()
class AMageImp : public AMageGoblin
{
	GENERATED_BODY()

public:

	AMageImp();
};

UCLASS()
class AMageMagmaGolem : public AMageGolem
{
	GENERATED_BODY()

public:

	AMageMagmaGolem();
};

/** Boss of the volcano. The ground explodes in a line towards the player, and the next time it throws a wave of fire */
UCLASS()
class AMageMagmaLord : public AMageBoss
{
	GENERATED_BODY()

public:

	AMageMagmaLord();

protected:

	virtual float SpecialAttack(const AMageCharacter* Target) override;

private:

	bool bEruption = false;
};

UCLASS()
class AMageAshBoar : public AMagePig
{
	GENERATED_BODY()

public:

	AMageAshBoar();
};

/** Fifth zone: ash and lava, home to imps, magma slimes and golems */
UCLASS()
class AMageVolcanoZone : public AMageHuntingZone
{
	GENERATED_BODY()

public:

	AMageVolcanoZone();
};
