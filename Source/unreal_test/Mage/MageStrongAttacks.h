#pragma once

#include "CoreMinimal.h"
#include "MageProjectile.h"
#include "MageStrongAttacks.generated.h"

/** Fire: explodes against the first enemy or wall, pushing everyone near */
UCLASS()
class AMageBigFireball : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageBigFireball();
protected:
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;
	virtual void HitWall() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ExplosionRadius = 150.0f;

private:

	void Explode();
};

/** Earth: rolls through enemies, pushing each of them once */
UCLASS()
class AMageBoulder : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageBoulder();
protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy) override;

private:

	TSet<TWeakObjectPtr<AMageCharacterBase>> AlreadyHit;
};

/** Wind: pushes at once every enemy in a short cone. The rest of its life is only visual */
UCLASS()
class AMageGust : public AActor
{
	GENERATED_BODY()

public:

	AMageGust();

	float Damage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Range = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float HalfAngle = 40.0f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Streaks;
};
