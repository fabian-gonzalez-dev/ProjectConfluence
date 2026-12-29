#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageSpikes.generated.h"

class UStaticMeshComponent;

/** Spikes that come out of the ground: damage once every enemy around and leave them unable to walk */
UCLASS()
class AMageSpikes : public AActor
{
	GENERATED_BODY()

public:

	AMageSpikes();

	float Damage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float RootDuration = 2.0f;

	/** Cracked ground that spreads up to the radius */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Stay up as long as the enemies are held */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Rocks;

private:

	void UpdateVisuals();
};
