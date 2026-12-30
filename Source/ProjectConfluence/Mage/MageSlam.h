#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageSlam.generated.h"

class UStaticMeshComponent;

/** Red area on the ground that warns where something heavy is about to land. Hurts and pushes whoever is still inside */
UCLASS()
class AMageSlam : public AActor
{
	GENERATED_BODY()

public:

	AMageSlam();

	static constexpr float Delay = 1.3f;
	static constexpr float Radius = 350.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Damage = 35.0f;

	/** The whole area, visible from the start */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Area;

	/** Grows until it fills the area, which is when it lands */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Fill;

private:

	void Land();
};
