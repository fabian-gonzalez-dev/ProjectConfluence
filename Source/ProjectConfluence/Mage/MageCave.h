#pragma once

#include "CoreMinimal.h"
#include "MageAnimals.h"
#include "MageBoss.h"
#include "MageHuntingZone.h"
#include "MageProjectile.h"
#include "MageCave.generated.h"

/** Crouches for a moment and leaps on the player from afar */
UCLASS()
class AMageSpider : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageSpider();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float LeapRange = 600.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float LeapInterval = 4.0f;

private:

	/** Zero when it is not about to leap */
	double CrouchEnd = 0.0;
	double NextLeapTime = 0.0;
	/** Decided when it crouches, so that it can be dodged */
	FVector LeapTarget = FVector::ZeroVector;
};

/** Weak and fast, always in a pack. Bites and runs on, and the more rats there are around it, the more often it bites */
UCLASS()
class AMageRat : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageRat();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PackRange = 400.0f;

	/** For each other rat within that range, up to 3 */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float FrenzyPerRat = 0.25f;

private:

	/** After a bite it runs in this direction until then */
	FVector RunDirection = FVector::ZeroVector;
	double RunEnd = 0.0;
};

/** Weak, comes with its queen */
UCLASS()
class AMageSpiderling : public AMageSpider
{
	GENERATED_BODY()

public:

	AMageSpiderling();
};

/** Boss of the cave. Jumps like a spider, only that it is much bigger, and then spits webs that slow */
UCLASS()
class AMageSpiderQueen : public AMageBoss
{
	GENERATED_BODY()

public:

	AMageSpiderQueen();

protected:

	virtual float SpecialAttack(const AMageCharacter* Target) override;

private:

	bool bSpitNext = false;
};

/** Slows whoever it hits */
UCLASS()
class AMageWeb : public AMageProjectile
{
	GENERATED_BODY()

public:

	AMageWeb();

protected:

	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;
};

UCLASS()
class AMageMole : public AMagePig
{
	GENERATED_BODY()

public:

	AMageMole();
};

/** Second zone: a dark cave of rats, bats and spiders */
UCLASS()
class AMageCaveZone : public AMageHuntingZone
{
	GENERATED_BODY()

public:

	AMageCaveZone();
};
