#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageAltar.generated.h"

class AMageCharacter;
class UStaticMeshComponent;

/** Where a mage adds elements when they have enough level, and chooses the ability of each button */
UCLASS()
class AMageAltar : public AActor
{
	GENERATED_BODY()

public:

	AMageAltar();

	/** The altar that a player is close enough to use, or null */
	static const AMageAltar* FindNear(const AMageCharacter* Player);

	bool IsInReach(const AActor* Player) const;

	/** To add one more, when they already have that many */
	int32 GetRequiredLevel(int32 Elements) const { return Elements < 2 ? SecondElementLevel : ThirdElementLevel; }

	/** In gold, to put another element in the place of one of them */
	int32 GetChangePrice(int32 MageLevel) const { return ChangePricePerLevel * MageLevel; }

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 SecondElementLevel = 5;

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 ThirdElementLevel = 10;

	UPROPERTY(EditAnywhere, Category="Mage", meta=(ClampMin="0"))
	int32 ChangePricePerLevel = 20;

	UPROPERTY(EditAnywhere, Category="Mage")
	float Reach = 300.0f;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Table;

	/** One per basic element */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Crystals;
};
