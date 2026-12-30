#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MageClasses.h"
#include "MageItems.h"
#include "MageTrades.h"
#include "MageSaveGame.generated.h"

/** Progress of a player, kept on their own computer */
UCLASS()
class UMageSaveGame : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 Experience = 0;

	UPROPERTY(EditAnywhere, Category="Mage")
	EMageClass MageClass = EMageClass::Fire;

	UPROPERTY()
	TArray<FMageItem> Bag;

	UPROPERTY()
	TArray<FMageItem> Equipment;

	UPROPERTY()
	TArray<FMageTradeProgress> Trades;

	UPROPERTY()
	bool bHasPet = false;

	UPROPERTY()
	TArray<int32> Food;
};
