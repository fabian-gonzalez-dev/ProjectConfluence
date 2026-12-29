#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageFireZone.generated.h"

class UStaticMeshComponent;

/** Explodes when it appears and then hurts the enemies that stand on it */
UCLASS()
class AMageFireZone : public AActor
{
	GENERATED_BODY()

public:

	AMageFireZone();

	/** Half in the explosion and half on the burning ground, for an enemy that stays from beginning to end */
	float Damage = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 BurnCount = 4;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:

	void DamageEnemies(float Amount);
	void Burn();

	FTimerHandle BurnTimer;
	int32 BurnsDone = 0;
};
