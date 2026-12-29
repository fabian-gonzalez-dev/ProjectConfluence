#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageSlime.generated.h"

/** Slow monster that goes straight for the nearest player and hurts on contact */
UCLASS()
class AMageSlime : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageSlime();

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;
};
