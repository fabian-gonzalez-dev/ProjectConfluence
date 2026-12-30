#pragma once

#include "CoreMinimal.h"
#include "MageAnimals.h"
#include "MageBoss.h"
#include "MageGoblin.h"
#include "MageGolem.h"
#include "MageHuntingZone.h"
#include "MageVolcano.generated.h"

/** Runs past the player again and again, leaving a trail of fire that cuts the way */
UCLASS()
class AMageSalamander : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageSalamander();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;

	/** Of each flame of the trail. Zero for none */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float TrailRadius = 75.0f;

	/** Per second */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float TrailDamage = 6.0f;

	/** How far it goes past the player before turning around */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Overrun = 400.0f;

private:

	/** Where it is running to until then, or until it arrives */
	FVector RunGoal = FVector::ZeroVector;
	double RunStart = 0.0;
	double RunEnd = 0.0;
	/** Of the last flame */
	FVector LastFlame = FVector(UE_BIG_NUMBER);
};

/** Small and without a trail, comes with the lord */
UCLASS()
class AMageSalamanderling : public AMageSalamander
{
	GENERATED_BODY()

public:

	AMageSalamanderling();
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

/** Fifth zone: ash and lava, home to imps, salamanders and golems */
UCLASS()
class AMageVolcanoZone : public AMageHuntingZone
{
	GENERATED_BODY()

public:

	AMageVolcanoZone();
};
