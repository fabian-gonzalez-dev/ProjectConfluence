#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageWave.generated.h"

class AMageCharacterBase;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Wide wave that advances, damaging and pushing once every enemy it reaches. Ends at walls */
UCLASS()
class AMageWave : public AActor
{
	GENERATED_BODY()

public:

	AMageWave();

	float Damage = 0.0f;

protected:

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnStopped(const FHitResult& Hit);

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float HalfWidth = 250.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float HalfDepth = 60.0f;

	/** Speed given to the pushed enemies, along the wave and upwards */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PushSpeed = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PushLift = 220.0f;

	/** Only touches walls: enemies are found by the width of the wave */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:

	TSet<TWeakObjectPtr<AMageCharacterBase>> AlreadyHit;
};
