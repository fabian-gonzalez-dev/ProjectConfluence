#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageFireZone.generated.h"

class UStaticMeshComponent;

/** Explodes when it appears and then burns the enemies that stand on it */
UCLASS()
class AMageFireZone : public AActor
{
	GENERATED_BODY()

public:

	AMageFireZone();

	float ExplosionDamage = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float BurnDamagePerSecond = 10.0f;

	/** How long an enemy keeps burning after leaving the zone */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float BurnDuration = 1.5f;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:

	void BurnEnemies();
	TArray<class AMageCharacterBase*> FindEnemies() const;

	FTimerHandle BurnTimer;
};
