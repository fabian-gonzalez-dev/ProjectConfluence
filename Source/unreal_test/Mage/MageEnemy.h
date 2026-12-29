#pragma once

#include "CoreMinimal.h"
#include "MageCharacterBase.h"
#include "MageEnemy.generated.h"

class AMageCharacter;
class UStaticMeshComponent;

/** Base for every monster. Each one decides what to do about the nearest player in UpdateBehavior */
UCLASS(Abstract)
class AMageEnemy : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageEnemy();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnDied() override;

	/** Server only, every frame while alive and with a living player */
	virtual void UpdateBehavior(AMageCharacter* Target) {}

	/** Server only, when there is no longer anyone near */
	virtual void OnTargetLost() {}

	bool IsTouching(const AMageCharacterBase* Other) const;

	/** Hurts the target if it is touching it, at most once per attack interval */
	void TryContactAttack(AMageCharacter* Target);

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AttackDamage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AttackInterval = 1.0f;

	/** Players farther than this are ignored */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SightRange = 2500.0f;

	double NextAttackTime = 0.0;

private:

	AMageCharacter* FindNearestPlayer() const;

	bool bHasTarget = false;
};
