#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageCraftingStation.generated.h"

class AMageCharacter;
class UStaticMeshComponent;

/** Where equipment is fused into a better rarity. An anvil next to a small furnace */
UCLASS()
class AMageCraftingStation : public AActor
{
	GENERATED_BODY()

public:

	AMageCraftingStation();

	/** Whether the player is close enough to one to use it */
	static bool IsNear(const AMageCharacter* Player);

	UPROPERTY(EditAnywhere, Category="Mage")
	float Reach = 300.0f;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Foot;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Anvil;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Furnace;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Fire;
};
