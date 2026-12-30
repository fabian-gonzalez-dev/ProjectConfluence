#pragma once

#include "CoreMinimal.h"
#include "MageAnimals.h"
#include "MageBoss.h"
#include "MageGoblin.h"
#include "MageGolem.h"
#include "MageHuntingZone.h"
#include "MageTundra.generated.h"

/** Very fast, hunts in packs. Bites and steps back before biting again */
UCLASS()
class AMageWolf : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageWolf();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;

private:

	double RetreatEnd = 0.0;
};

/** Weak, comes with the giant */
UCLASS()
class AMageWolfPup : public AMageWolf
{
	GENERATED_BODY()

public:

	AMageWolfPup();
};

/** Slows whoever it hits */
UCLASS()
class AMageFrostBolt : public AMageGoblinStone
{
	GENERATED_BODY()

public:

	AMageFrostBolt();

protected:

	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;
};

/** Goblin that throws frost instead of stones */
UCLASS()
class AMageFrostShaman : public AMageGoblin
{
	GENERATED_BODY()

public:

	AMageFrostShaman();
};

UCLASS()
class AMageIceGolem : public AMageGolem
{
	GENERATED_BODY()

public:

	AMageIceGolem();
};

/** Boss of the snow. Hits the ground under the player and around them, so that they have to choose where to go */
UCLASS()
class AMageFrostGiant : public AMageBoss
{
	GENERATED_BODY()

public:

	AMageFrostGiant();

protected:

	virtual float SpecialAttack(const AMageCharacter* Target) override;
};

UCLASS()
class AMageSnowHare : public AMageChicken
{
	GENERATED_BODY()

public:

	AMageSnowHare();
};

/** Fourth zone: snow and ice, home to wolves, shamans and golems */
UCLASS()
class AMageTundraZone : public AMageHuntingZone
{
	GENERATED_BODY()

public:

	AMageTundraZone();
};
