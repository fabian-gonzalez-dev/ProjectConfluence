#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageTornado.generated.h"

class UStaticMeshComponent;

/** Stays in place, dragging the enemies around it to its center while damaging them */
UCLASS()
class AMageTornado : public AActor
{
	GENERATED_BODY()

public:

	AMageTornado();

	/** Taken by an enemy that stays inside from beginning to end */
	float TotalDamage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PullSpeed = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float DamageInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 DamageCount = 6;

	/** Shows the reach on the ground */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Stacked discs, wider towards the top */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Rings;

private:

	void HitEnemies();

	FTimerHandle DamageTimer;
	int32 DamagesDone = 0;
};
