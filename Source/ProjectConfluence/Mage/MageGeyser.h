#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageGeyser.generated.h"

class UStaticMeshComponent;

/** Marks the ground and shortly after bursts, damaging once every enemy on it */
UCLASS()
class AMageGeyser : public AActor
{
	GENERATED_BODY()

public:

	AMageGeyser();

	float Damage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void UpdateVisuals();

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 400.0f;

	/** From the cast to the burst */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Delay = 0.5f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Jets that shoot up at the burst */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Jets;

private:

	void Burst();
};
