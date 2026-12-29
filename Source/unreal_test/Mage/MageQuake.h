#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageQuake.generated.h"

class UStaticMeshComponent;

/** Damages once every enemy around it when it appears. The rest of its life is only visual */
UCLASS()
class AMageQuake : public AActor
{
	GENERATED_BODY()

public:

	AMageQuake();

	float Damage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 400.0f;

	/** Cracked ground that spreads up to the radius */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Rocks that rise at the edge and sink again */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Rocks;

private:

	void UpdateVisuals();
};
