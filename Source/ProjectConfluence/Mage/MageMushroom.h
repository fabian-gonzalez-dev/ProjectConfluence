#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageMushroom.generated.h"

/** Slow and tough. Fills the ground around it with poisonous spores when someone gets close, and once more when it dies */
UCLASS()
class AMageMushroomBrute : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageMushroomBrute();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;
	virtual void OnDied() override;

	/** Releases them when a player is closer than this */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SporeRange = 220.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SporeRadius = 260.0f;

	/** Per second */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SporeDamage = 7.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SporeInterval = 6.0f;

private:

	void ReleaseSpores();

	double NextSporeTime = 0.0;
	/** Stands still until then */
	double RestEnd = 0.0;
};
