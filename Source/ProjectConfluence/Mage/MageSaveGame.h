#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MageClasses.h"
#include "MageItems.h"
#include "MagePets.h"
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

	/** Only in old files, from when the whole class changed at the altar. Becomes the build when loading */
	UPROPERTY()
	EMageClass MageClass = EMageClass::Fire;

	UPROPERTY()
	FMageBuild Build;

	UPROPERTY()
	TArray<FMageItem> Bag;

	UPROPERTY()
	TArray<FMageItem> Equipment;

	UPROPERTY()
	TArray<FMageItem> Stash;

	UPROPERTY()
	TArray<FMageTradeProgress> Trades;

	/** Only in old files, from when the King Slime gave the only pet. Becomes part of Pets when loading */
	UPROPERTY()
	bool bHasPet = false;

	UPROPERTY()
	TArray<EMagePetKind> Pets;

	UPROPERTY()
	EMagePetKind Pet = EMagePetKind::LittleSlime;

	UPROPERTY()
	EMageRarity PetFilter = EMageRarity::Common;

	UPROPERTY()
	TArray<int32> Food;

	UPROPERTY()
	int32 Gold = 0;
};
