#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageAltar.generated.h"

class AMageCharacter;
class UStaticMeshComponent;

/** Where a mage with enough level adds a second element, which changes their whole class */
UCLASS()
class AMageAltar : public AActor
{
	GENERATED_BODY()

public:

	AMageAltar();

	/** The altar that a player is close enough to use, or null */
	static const AMageAltar* FindNear(const AMageCharacter* Player);

	bool IsInReach(const AActor* Player) const;

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 RequiredLevel = 5;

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
