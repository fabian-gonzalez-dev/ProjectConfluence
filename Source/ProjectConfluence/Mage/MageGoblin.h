#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageProjectile.h"
#include "MageGoblin.generated.h"

/** Slower than the projectiles of the players, so that it can be dodged */
UCLASS()
class AMageGoblinStone : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageGoblinStone();
};

/** Keeps its distance and throws stones when it can see the player */
UCLASS()
class AMageGoblin : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageGoblin();

protected:

	virtual void BeginPlay() override;
	virtual void UpdateBehavior(AMageCharacter* Target) override;

	/** Backs off when the player is closer than this */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MinDistance = 450.0f;

	/** Gets closer when the player is farther than this. Also the reach of the attack */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MaxDistance = 750.0f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Head;

private:

	bool CanSee(const AMageCharacter* Target) const;
	void ThrowStone(const FVector& Direction);
};
