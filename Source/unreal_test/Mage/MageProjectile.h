#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageProjectile.generated.h"

class AMageCharacterBase;
class UPointLightComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Fireball, and base for the projectiles of the other classes. Flies straight and damages the first enemy of its instigator that it touches. Passes through allies */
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

	/** Server only */
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy);

	/** Server only */
	virtual void HitWall() {}

	/** Goes on after hitting an enemy */
	bool bPiercing = false;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor Color = FLinearColor(1.0f, 0.2f, 0.0f);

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
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:

	/** Prevents hitting two enemies touched in the same frame */
	bool bSpent = false;
};
