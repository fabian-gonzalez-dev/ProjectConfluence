#pragma once

#include "CoreMinimal.h"
#include "MageResources.h"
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

/** What is in a space of the bag: a piece of equipment, or a stack of a resource. The values of a piece are calculated from its slot,
 *  rarity, tier and level, so nothing else has to be saved or sent */
USTRUCT()
struct FMageItem
{
	GENERATED_BODY()

	UPROPERTY()
	EMageItemSlot Slot = EMageItemSlot::Staff;

	UPROPERTY()
	EMageRarity Rarity = EMageRarity::Common;

	/** Of a piece. Zero in an empty space and in a stack */
	UPROPERTY()
	int32 Level = 0;

	/** Of the hunting zone it comes from: 1 for the first one. Resources have it too */
	UPROPERTY()
	int32 Tier = 1;

	/** Only means something in a stack */
	UPROPERTY()
	EMageResource Resource = EMageResource::Ore;

	/** Of a stack. Zero in a piece */
	UPROPERTY()
	int32 Amount = 0;

	static FMageItem MakeStack(EMageResource Resource, int32 Tier, int32 Amount)
	{
		FMageItem Stack;
		Stack.Resource = Resource;
		Stack.Tier = Tier;
		Stack.Amount = Amount;
		return Stack;
	}

	bool IsStack() const { return Amount > 0; }
	bool IsPiece() const { return Level > 0 && !IsStack(); }
	bool IsEmpty() const { return !IsStack() && !IsPiece(); }

	/** Whether both are the same resource, and could be together */
	bool StacksWith(const FMageItem& Other) const { return IsStack() && Other.IsStack() && Resource == Other.Resource && Tier == Other.Tier; }

	bool operator==(const FMageItem& Other) const
	{
		return Slot == Other.Slot && Rarity == Other.Rarity && Level == Other.Level && Tier == Other.Tier && Resource == Other.Resource && Amount == Other.Amount;
	}
};

namespace MageItems
{
	constexpr int32 BagSize = 50;
	constexpr int32 StashSize = 100;
	constexpr int32 SlotCount = static_cast<int32>(EMageItemSlot::Count);

	/** Within its tier. Pieces are found at level 1 and go up at the crafting station */
	constexpr int32 MaxLevel = 10;
	constexpr int32 MaxTier = 10;

	/** Testing aid, never in the final game: every monster drops good pieces and fusions never fail, to reach the next zones quickly.
	 *  In the console: Mage.EasyLoot 0 or 1 */
	bool IsEasyLoot();
	void SetEasyLoot(bool bEasy);

	/** Extra damage of a critical hit */
	constexpr float CriticalMultiplier = 1.5f;

	FString GetSlotName(EMageItemSlot Slot);
	FString GetName(const FMageItem& Item);
	FString GetName(EMageRarity Rarity);
	FLinearColor GetColor(EMageRarity Rarity);

	/** Improvement of the stat of its slot: life and mana in points, everything else as a fraction (0.1 is 10 %) */
	float GetValue(const FMageItem& Item);

	/** E.g. "+10 % damage" */
	FString DescribeValue(const FMageItem& Item);

	int32 GetPower(const FMageItem& Item);

	/** Gold that the shop gives for a piece, or for a whole stack. Zero for an empty space */
	int32 GetPrice(const FMageItem& Item);

	/** Roll goes from 0 to 1. Returns Count when nothing falls. From rare up they are only obtained by fusing */
	EMageRarity RollRarity(float Roll, float ChanceMultiplier);

	/** Of every piece that a boss drops */
	EMageRarity GetBossRarity();

	/** Pieces spent in a fusion, whether it works or not, besides the main one */
	constexpr int32 FusionMaterials = 3;

	/** The best rarity cannot be improved */
	inline bool CanBeFused(const FMageItem& Item) { return Item.IsPiece() && Item.Rarity < EMageRarity::Legendary; }

	/** The same piece, one rarity better */
	FMageItem GetFused(const FMageItem& Item);

	/** From 0 to 1, of improving a piece of this rarity */
	float GetFusionChance(EMageRarity Rarity, int32 CraftingLevel);

	/** Crafting experience of trying it, whether it works or not */
	int32 GetFusionExperience(EMageRarity Rarity);

	/** The refined resource that improves the pieces of that slot */
	EMageResource GetMaterial(EMageItemSlot Slot);

	/** How many of them it takes to go up from that level */
	inline int32 GetLevelUpCost(int32 Level) { return Level; }

	inline bool CanLevelUp(const FMageItem& Item) { return Item.IsPiece() && Item.Level < MaxLevel; }

	/** The same piece, one level higher */
	FMageItem GetLeveledUp(const FMageItem& Item);

	// Resources in a bag or a stash
	int32 CountResource(const TArray<FMageItem>& Items, EMageResource Resource, int32 Tier);
	/** Into the stacks that are not full, and then into the empty spaces. If not all of it fits, nothing changes and returns false */
	bool AddStack(TArray<FMageItem>& Items, const FMageItem& Stack);
	/** If there are not enough, nothing changes and returns false */
	bool TakeResource(TArray<FMageItem>& Items, EMageResource Resource, int32 Tier, int32 Amount);

	/** Pieces first, by kind, in the order of EMageItemSlot, then the best rarity first, then the highest tier and then the highest level.
	 *  Then the resources, with their stacks joined. The empty spaces go last */
	void Sort(TArray<FMageItem>& Items);

	/** Empty if it could not exist, e.g. from a modified file. A level above the highest is brought down to it */
	FMageItem Validate(const FMageItem& Item);
}
