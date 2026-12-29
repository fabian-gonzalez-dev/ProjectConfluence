#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageSpikes.generated.h"

class UStaticMeshComponent;

/** Spikes that come out of the ground: damage once every enemy around. The rest of their life is only visual */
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

	/** Cracked ground that spreads up to the radius */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Come out and sink again */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Rocks;

private:

	void UpdateVisuals();
};
