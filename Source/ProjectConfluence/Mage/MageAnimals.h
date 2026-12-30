#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageFood.h"
#include "MageAnimals.generated.h"

/** Wanders around, runs away when it is hurt, never attacks and leaves an ingredient for cooking */
UCLASS(Abstract)
class AMageAnimal : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageAnimal();

protected:

	virtual void BeginPlay() override;
	virtual void UpdateBehavior(AMageCharacter* Target) override;
	virtual void DropLoot(const AMageCharacter* Player) const override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	EMageFood Ingredient = EMageFood::RawChicken;

	/** Beak or snout */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Nose;

	FLinearColor NoseColor = FLinearColor::White;

private:

	/** Zero when it stands still */
	FVector Direction = FVector::ZeroVector;
	double NextTurnTime = 0.0;
	double FleeEnd = 0.0;
	float LastHealth = 0.0f;
	bool bFleeing = false;
};

UCLASS()
class AMageChicken : public AMageAnimal
{
	GENERATED_BODY()

public:

	AMageChicken();
};

UCLASS()
class AMagePig : public AMageAnimal
{
	GENERATED_BODY()

public:

	AMagePig();
};
