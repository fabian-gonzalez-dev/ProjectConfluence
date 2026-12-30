#pragma once

#include "CoreMinimal.h"
#include "MageBoss.h"
#include "MageSlime.h"
#include "MageKingSlime.generated.h"

/** Weak slime that comes with its king. Gives almost nothing, so that it is not worth farming */
UCLASS()
class AMageSmallSlime : public AMageSlime
{
	GENERATED_BODY()

public:

	AMageSmallSlime();
};

/** Boss of the first zone. Jumps on the players */
UCLASS()
class AMageKingSlime : public AMageBoss
{
	GENERATED_BODY()

public:

	AMageKingSlime();

protected:

	virtual float SpecialAttack(const AMageCharacter* Target) override { return JumpOn(Target); }
};
