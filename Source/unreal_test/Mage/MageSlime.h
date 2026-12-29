#pragma once

#include "CoreMinimal.h"
#include "MageCharacterBase.h"
#include "MageSlime.generated.h"

class UStaticMeshComponent;

/** Slow monster that goes straight for the nearest player and hurts on contact */
UCLASS()
class AMageSlime : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageSlime();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnDied() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ContactDamage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AttackInterval = 1.0f;

private:

	class AMageCharacter* FindNearestPlayer() const;

	double NextAttackTime = 0.0;
};
