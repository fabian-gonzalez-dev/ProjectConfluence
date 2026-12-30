#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageGolem.generated.h"

/** Slow and tough. When it gets close it stops, marks the ground around itself and hits it. Each kind sets its colors */
UCLASS(Abstract)
class AMageGolem : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageGolem();

	virtual FLinearColor GetPartColor(const UStaticMeshComponent* Part) const override;

protected:

	virtual void UpdateBehavior(AMageCharacter* Target) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlamRadius = 300.0f;

	/** Of its eyes and its core */
	FLinearColor GlowColor = FLinearColor::White;

private:

	double RestEnd = 0.0;
};
