#include "MageItems.h"
#include "HAL/IConsoleManager.h"

namespace
{
#if UE_BUILD_SHIPPING
	bool bEasyLoot = false;
#else
	bool bEasyLoot = true;
	FAutoConsoleVariableRef EasyLootVariable(TEXT("Mage.EasyLoot"), bEasyLoot,
		TEXT("Testing aid: every monster drops rare pieces or better, bosses drop legendary ones and fusions never fail"));
#endif

	struct FSlotInfo
	{
		const TCHAR* Name;
		const TCHAR* Stat;
		/** Of a common piece of level 1 */
		float BaseValue;
		bool bPercentage;
	};

	// In the order of EMageItemSlot
	const FSlotInfo Slots[] = {
		{ TEXT("Staff"), TEXT("damage"), 0.05f, true },
		{ TEXT("Grimoire"), TEXT("cooldown reduction"), 0.02f, true },
		{ TEXT("Hat"), TEXT("critical chance"), 0.02f, true },
		{ TEXT("Robe"), TEXT("damage reduction"), 0.02f, true },
		{ TEXT("Gloves"), TEXT("attack speed"), 0.03f, true },
		{ TEXT("Boots"), TEXT("movement speed"), 0.02f, true },
		{ TEXT("Amulet"), TEXT("mana recovery"), 0.05f, true },
		{ TEXT("Life Ring"), TEXT("life"), 5.0f, false },
		{ TEXT("Mana Ring"), TEXT("mana"), 5.0f, false },
	};
	static_assert(UE_ARRAY_COUNT(Slots) == MageItems::SlotCount);

	struct FRarityInfo
	{
		const TCHAR* Name;
		FLinearColor Color;
		float Multiplier;
		/** Chance that a common monster drops a piece of this rarity */
		float DropChance;
		/** The same, with Mage.EasyLoot */
		float EasyDropChance;
		/** Chance of fusing it into the next rarity, at crafting level 1 */
		float FusionChance;
		int32 FusionExperience;
		/** Gold for a piece of tier 1 and level 1 */
		int32 Price;
	};

	// In the order of EMageRarity
	const FRarityInfo Rarities[] = {
		{ TEXT("Common"), FLinearColor(0.75f, 0.75f, 0.75f), 1.0f, 0.20f, 0.0f, 0.9f, 10, 5 },
		{ TEXT("Uncommon"), FLinearColor(0.08f, 0.6f, 0.08f), 1.5f, 0.10f, 0.0f, 0.7f, 20, 15 },
		{ TEXT("Rare"), FLinearColor(0.05f, 0.25f, 1.0f), 2.0f, 0.0f, 0.4f, 0.45f, 40, 45 },
		{ TEXT("Epic"), FLinearColor(0.45f, 0.06f, 0.85f), 3.0f, 0.0f, 0.4f, 0.25f, 80, 120 },
		{ TEXT("Legendary"), FLinearColor(1.0f, 0.55f, 0.03f), 4.0f, 0.0f, 0.2f, 0.0f, 0, 300 },
	};
	static_assert(UE_ARRAY_COUNT(Rarities) == static_cast<int32>(EMageRarity::Count));

	/** A tenth more per level. A tier is worth as much as all the levels of the one before */
	float GetScale(const FMageItem& Item)
	{
		return !Item.IsPiece() ? 0.0f : Rarities[static_cast<int32>(Item.Rarity)].Multiplier * (1.0f + 0.1f * ((Item.Tier - 1) * MageItems::MaxLevel + Item.Level - 1));
	}
}

bool MageItems::IsEasyLoot()
{
	return bEasyLoot;
}

void MageItems::SetEasyLoot(bool bEasy)
{
	bEasyLoot = bEasy;
}

FString MageItems::GetSlotName(EMageItemSlot Slot)
{
	return Slots[static_cast<int32>(Slot)].Name;
}

FString MageItems::GetName(const FMageItem& Item)
{
	if (Item.IsStack())
	{
		return FString::Printf(TEXT("%s T%d"), *MageResources::GetName(Item.Resource), Item.Tier);
	}
	return FString::Printf(TEXT("%s %s"), Rarities[static_cast<int32>(Item.Rarity)].Name, *GetSlotName(Item.Slot));
}

FString MageItems::GetName(EMageRarity Rarity)
{
	return Rarities[static_cast<int32>(Rarity)].Name;
}

FLinearColor MageItems::GetColor(EMageRarity Rarity)
{
	return Rarities[static_cast<int32>(Rarity)].Color;
}

float MageItems::GetValue(const FMageItem& Item)
{
	return Slots[static_cast<int32>(Item.Slot)].BaseValue * GetScale(Item);
}

FString MageItems::DescribeValue(const FMageItem& Item)
{
	const FSlotInfo& Info = Slots[static_cast<int32>(Item.Slot)];
	return Info.bPercentage ? FString::Printf(TEXT("+%.1f %% %s"), GetValue(Item) * 100.0f, Info.Stat)
		: FString::Printf(TEXT("+%.1f %s"), GetValue(Item), Info.Stat);
}

int32 MageItems::GetPower(const FMageItem& Item)
{
	return FMath::RoundToInt(10.0f * GetScale(Item));
}

int32 MageItems::GetPrice(const FMageItem& Item)
{
	// Like the experience and the gold of the monsters of each tier
	const int32 TierScale = 2 * Item.Tier - 1;
	if (Item.IsStack())
	{
		return Item.Amount * TierScale * (MageResources::IsRaw(Item.Resource) ? MageResources::RawPrice : MageResources::RefinedPrice);
	}
	// A tenth more per level
	return Item.IsPiece() ? Rarities[static_cast<int32>(Item.Rarity)].Price * TierScale * (9 + Item.Level) / 10 : 0;
}

EMageRarity MageItems::RollRarity(float Roll, float ChanceMultiplier)
{
	// From the best to the worst
	float Chance = 0.0f;
	for (int32 Index = UE_ARRAY_COUNT(Rarities) - 1; Index >= 0; --Index)
	{
		Chance += (bEasyLoot ? Rarities[Index].EasyDropChance : Rarities[Index].DropChance) * ChanceMultiplier;
		if (Roll < Chance)
		{
			return static_cast<EMageRarity>(Index);
		}
	}
	return EMageRarity::Count;
}

EMageRarity MageItems::GetBossRarity()
{
	return bEasyLoot ? EMageRarity::Legendary : EMageRarity::Uncommon;
}

FMageItem MageItems::GetFused(const FMageItem& Item)
{
	FMageItem Fused = Item;
	if (CanBeFused(Item))
	{
		Fused.Rarity = static_cast<EMageRarity>(static_cast<int32>(Item.Rarity) + 1);
	}
	return Fused;
}

float MageItems::GetFusionChance(EMageRarity Rarity, int32 CraftingLevel)
{
	// One more point per level
	const float Chance = Rarities[static_cast<int32>(Rarity)].FusionChance;
	return Chance > 0.0f && bEasyLoot ? 1.0f : Chance > 0.0f ? FMath::Min(Chance + 0.01f * (CraftingLevel - 1), 1.0f) : 0.0f;
}

int32 MageItems::GetFusionExperience(EMageRarity Rarity)
{
	return Rarities[static_cast<int32>(Rarity)].FusionExperience;
}

EMageResource MageItems::GetMaterial(EMageItemSlot Slot)
{
	switch (Slot)
	{
	case EMageItemSlot::Staff:
	case EMageItemSlot::Grimoire:
		return EMageResource::Planks;
	case EMageItemSlot::Hat:
	case EMageItemSlot::Robe:
		return EMageResource::Cloth;
	case EMageItemSlot::Gloves:
	case EMageItemSlot::Boots:
		return EMageResource::Leather;
	default:
		return EMageResource::Ingot;
	}
}

FMageItem MageItems::GetLeveledUp(const FMageItem& Item)
{
	FMageItem Better = Item;
	Better.Level += CanLevelUp(Item) ? 1 : 0;
	return Better;
}

int32 MageItems::CountResource(const TArray<FMageItem>& Items, EMageResource Resource, int32 Tier)
{
	const FMageItem Wanted = FMageItem::MakeStack(Resource, Tier, 1);
	int32 Total = 0;
	for (const FMageItem& Item : Items)
	{
		Total += Item.StacksWith(Wanted) ? Item.Amount : 0;
	}
	return Total;
}

bool MageItems::AddStack(TArray<FMageItem>& Items, const FMageItem& Stack)
{
	int32 Room = 0;
	for (const FMageItem& Item : Items)
	{
		Room += Item.IsEmpty() ? MageResources::StackSize : Item.StacksWith(Stack) ? FMath::Max(MageResources::StackSize - Item.Amount, 0) : 0;
	}
	if (!Stack.IsStack() || Room < Stack.Amount)
	{
		return false;
	}

	int32 Left = Stack.Amount;
	for (const bool bEmptySpaces : { false, true })
	{
		for (FMageItem& Item : Items)
		{
			if (Left > 0 && (bEmptySpaces ? Item.IsEmpty() : Item.StacksWith(Stack) && Item.Amount < MageResources::StackSize))
			{
				const int32 Before = Item.Amount;
				Item = FMageItem::MakeStack(Stack.Resource, Stack.Tier, FMath::Min(Before + Left, MageResources::StackSize));
				Left -= Item.Amount - Before;
			}
		}
	}
	return true;
}

bool MageItems::TakeResource(TArray<FMageItem>& Items, EMageResource Resource, int32 Tier, int32 Amount)
{
	if (Amount <= 0 || CountResource(Items, Resource, Tier) < Amount)
	{
		return false;
	}

	// From the last ones, which are those that are not full
	const FMageItem Wanted = FMageItem::MakeStack(Resource, Tier, 1);
	for (int32 Index = Items.Num() - 1; Index >= 0 && Amount > 0; --Index)
	{
		if (Items[Index].StacksWith(Wanted))
		{
			const int32 Taken = FMath::Min(Items[Index].Amount, Amount);
			Amount -= Taken;
			Items[Index].Amount -= Taken;
			if (Items[Index].Amount == 0)
			{
				Items[Index] = FMageItem();
			}
		}
	}
	return true;
}

void MageItems::Sort(TArray<FMageItem>& Items)
{
	// Taking all the stacks out and putting them back joins them. They never need more spaces than before
	TArray<FMageItem> Stacks;
	for (FMageItem& Item : Items)
	{
		if (Item.IsStack())
		{
			Stacks.Add(Item);
			Item = FMageItem();
		}
	}
	for (const FMageItem& Stack : Stacks)
	{
		AddStack(Items, Stack);
	}

	Items.StableSort([](const FMageItem& A, const FMageItem& B)
	{
		if (A.IsEmpty() || B.IsEmpty())
		{
			return !A.IsEmpty() && B.IsEmpty();
		}
		if (A.IsStack() || B.IsStack())
		{
			return A.IsStack() != B.IsStack() ? B.IsStack() : A.Resource != B.Resource ? A.Resource < B.Resource
				: A.Tier != B.Tier ? A.Tier > B.Tier : A.Amount > B.Amount;
		}
		return A.Slot != B.Slot ? A.Slot < B.Slot : A.Rarity != B.Rarity ? A.Rarity > B.Rarity : A.Tier != B.Tier ? A.Tier > B.Tier : A.Level > B.Level;
	});
}

FMageItem MageItems::Validate(const FMageItem& Item)
{
	if (Item.Tier < 1 || Item.Tier > MaxTier)
	{
		return FMageItem();
	}
	if (Item.IsStack())
	{
		return Item.Resource < EMageResource::Count ? FMageItem::MakeStack(Item.Resource, Item.Tier, FMath::Min(Item.Amount, MageResources::StackSize)) : FMageItem();
	}

	// Before there were tiers, levels could go above the highest one of now
	FMageItem Valid = Item;
	Valid.Level = FMath::Min(Item.Level, MaxLevel);
	Valid.Resource = EMageResource::Ore;
	Valid.Amount = 0;
	return Item.Slot < EMageItemSlot::Count && Item.Rarity < EMageRarity::Count && Item.Level > 0 ? Valid : FMageItem();
}
