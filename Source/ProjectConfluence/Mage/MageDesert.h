#pragma once

#include "CoreMinimal.h"
#include "MageAnimals.h"
#include "MageBoss.h"
#include "MageHuntingZone.h"
#include "MageProjectile.h"
#include "MageDesert.generated.h"

/** Quick, and its sting keeps hurting for a while */
UCLASS()
class AMageScorpion : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageScorpion();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;
};

/** Weak, comes with its emperor */
UCLASS()
class AMageSmallScorpion : public AMageScorpion
{
	GENERATED_BODY()

public:

	AMageSmallScorpion();
};

/** Very slow and tough, and hits hard */
UCLASS()
class AMageMummy : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageMummy();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override { Chase(Target); }
};

/** Keeps hurting for a while */
UCLASS()
class AMageVenom : public AMageProjectile
{
	GENERATED_BODY()

public:

	AMageVenom();

protected:

	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;
};

/** Boss of the desert. Shoots venom from its tail: a wide fan, and the next time all around */
UCLASS()
class AMageEmperorScorpion : public AMageBoss
{
	GENERATED_BODY()

public:

	AMageEmperorScorpion();

protected:

	virtual float SpecialAttack(const AMageCharacter* Target) override;

private:

	bool bAllAround = false;
};

UCLASS()
class AMageCamel : public AMagePig
{
	GENERATED_BODY()

public:

	AMageCamel();
};

/** Third zone: a desert with ruins, home to scorpions, mummies and beetles */
UCLASS()
class AMageDesertZone : public AMageHuntingZone
{
	GENERATED_BODY()

public:

	AMageDesertZone();
};
