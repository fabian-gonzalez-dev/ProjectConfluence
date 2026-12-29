#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Flies straight and damages the first enemy of its instigator that it touches. Passes through allies */
UCLASS()
class AMageProjectile : public AActor
{
	GENERATED_BODY()

public:

	AMageProjectile();

	float Damage = 0.0f;

protected:

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnStopped(const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:

	/** Prevents hitting two enemies touched in the same frame */
	bool bSpent = false;
};
