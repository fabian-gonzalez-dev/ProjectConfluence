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

/** Keeps its distance and throws stones when it can see the player. Also the base of those of other zones that throw something else */
UCLASS()
class AMageGoblin : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageGoblin();

	virtual FLinearColor GetPartColor(const UStaticMeshComponent* Part) const override { return Part == Head ? HeadColor : Super::GetPartColor(Part); }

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

	FLinearColor HeadColor = FLinearColor(0.3f, 0.5f, 0.05f);

	/** What it throws */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<AMageProjectile> Projectile;

private:

	bool CanSee(const AMageCharacter* Target) const;
};
