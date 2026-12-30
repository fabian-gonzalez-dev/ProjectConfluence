#pragma once

#include "CoreMinimal.h"
#include "MageItems.generated.h"

/** Where a piece is worn. There is one of each, and each one improves a different stat */
UENUM()
enum class EMageItemSlot : uint8
{
	Staff,
	Grimoire,
	Hat,
	Robe,
	Gloves,
	Boots,
	Amulet,
	LifeRing,
	ManaRing,

	Count UMETA(Hidden)
};

UENUM()
enum class EMageRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic,
	Legendary,

	Count UMETA(Hidden)
};

/** Where a player keeps pieces */
UENUM()
enum class EMageStorage : uint8
{
	Bag,
	Equipment,
	/** Only within reach next to the one in the city */
	Stash
};

/** A piece of equipment. Its values are calculated from these three, so nothing else has to be saved or sent */
USTRUCT()
struct FMageItem
{
	GENERATED_BODY()

	UPROPERTY()
	EMageItemSlot Slot = EMageItemSlot::Staff;

	UPROPERTY()
	EMageRarity Rarity = EMageRarity::Common;

	/** Zero in an empty space */
	UPROPERTY()
	int32 Level = 0;

	bool IsEmpty() const { return Level <= 0; }
	bool operator==(const FMageItem& Other) const { return Slot == Other.Slot && Rarity == Other.Rarity && Level == Other.Level; }
};

namespace MageItems
{
	constexpr int32 BagSize = 50;
	constexpr int32 StashSize = 100;
	constexpr int32 SlotCount = static_cast<int32>(EMageItemSlot::Count);

	/** Extra damage of a critical hit */
	constexpr float CriticalMultiplier = 1.5f;

	FString GetSlotName(EMageItemSlot Slot);
	FString GetName(const FMageItem& Item);
	FLinearColor GetColor(EMageRarity Rarity);

	/** Improvement of the stat of its slot: life and mana in points, everything else as a fraction (0.1 is 10 %) */
	float GetValue(const FMageItem& Item);

	/** E.g. "+10 % damage" */
	FString DescribeValue(const FMageItem& Item);

	int32 GetPower(const FMageItem& Item);

	/** Roll goes from 0 to 1. Returns Count when nothing falls. From rare up they are only obtained by fusing */
	EMageRarity RollRarity(float Roll, float ChanceMultiplier);

	/** Pieces spent in a fusion, whether it works or not, besides the main one */
	constexpr int32 FusionMaterials = 3;

	/** The best rarity cannot be improved */
	inline bool CanBeFused(const FMageItem& Item) { return !Item.IsEmpty() && Item.Rarity < EMageRarity::Legendary; }

	/** The same piece, one rarity better */
	FMageItem GetFused(const FMageItem& Item);

	/** From 0 to 1, of improving a piece of this rarity */
	float GetFusionChance(EMageRarity Rarity, int32 CraftingLevel);

	/** Crafting experience of trying it, whether it works or not */
	int32 GetFusionExperience(EMageRarity Rarity);

	/** By kind, in the order of EMageItemSlot, then the best rarity first and then the highest level. The empty spaces go last */
	void Sort(TArray<FMageItem>& Items);

	/** Empty if it could not exist, e.g. from a modified file */
	FMageItem Validate(const FMageItem& Item);
}
