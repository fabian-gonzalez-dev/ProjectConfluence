#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageBat.generated.h"

/** Fast and fragile, comes in groups. Zigzags towards the nearest player. It only looks like it flies: it moves on the floor */
UCLASS()
class AMageBat : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageBat();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void UpdateBehavior(AMageCharacter* Target) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> LeftWing;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> RightWing;

private:

	/** So that a group does not move in unison */
	float Phase = 0.0f;
};
