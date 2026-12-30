#include "MageItems.h"

namespace
{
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
		/** Chance of fusing it into the next rarity, at crafting level 1 */
		float FusionChance;
		int32 FusionExperience;
	};

	// In the order of EMageRarity
	const FRarityInfo Rarities[] = {
		{ TEXT("Common"), FLinearColor(0.75f, 0.75f, 0.75f), 1.0f, 0.20f, 0.9f, 10 },
		{ TEXT("Uncommon"), FLinearColor(0.08f, 0.6f, 0.08f), 1.5f, 0.10f, 0.7f, 20 },
		{ TEXT("Rare"), FLinearColor(0.05f, 0.25f, 1.0f), 2.0f, 0.0f, 0.45f, 40 },
		{ TEXT("Epic"), FLinearColor(0.45f, 0.06f, 0.85f), 3.0f, 0.0f, 0.25f, 80 },
		{ TEXT("Legendary"), FLinearColor(1.0f, 0.55f, 0.03f), 4.0f, 0.0f, 0.0f, 0 },
	};
	static_assert(UE_ARRAY_COUNT(Rarities) == static_cast<int32>(EMageRarity::Count));

	/** A tenth more per level */
	float GetScale(const FMageItem& Item)
	{
		return Item.IsEmpty() ? 0.0f : Rarities[static_cast<int32>(Item.Rarity)].Multiplier * (1.0f + 0.1f * (Item.Level - 1));
	}
}

FString MageItems::GetSlotName(EMageItemSlot Slot)
{
	return Slots[static_cast<int32>(Slot)].Name;
}

FString MageItems::GetName(const FMageItem& Item)
{
	return FString::Printf(TEXT("%s %s"), Rarities[static_cast<int32>(Item.Rarity)].Name, *GetSlotName(Item.Slot));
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

EMageRarity MageItems::RollRarity(float Roll, float ChanceMultiplier)
{
	// From the best to the worst
	float Chance = 0.0f;
	for (int32 Index = UE_ARRAY_COUNT(Rarities) - 1; Index >= 0; --Index)
	{
		Chance += Rarities[Index].DropChance * ChanceMultiplier;
		if (Roll < Chance)
		{
			return static_cast<EMageRarity>(Index);
		}
	}
	return EMageRarity::Count;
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
	return Chance > 0.0f ? FMath::Min(Chance + 0.01f * (CraftingLevel - 1), 1.0f) : 0.0f;
}

int32 MageItems::GetFusionExperience(EMageRarity Rarity)
{
	return Rarities[static_cast<int32>(Rarity)].FusionExperience;
}

void MageItems::Sort(TArray<FMageItem>& Items)
{
	Items.StableSort([](const FMageItem& A, const FMageItem& B)
	{
		if (A.IsEmpty() || B.IsEmpty())
		{
			return !A.IsEmpty() && B.IsEmpty();
		}
		return A.Slot != B.Slot ? A.Slot < B.Slot : A.Rarity != B.Rarity ? A.Rarity > B.Rarity : A.Level > B.Level;
	});
}

FMageItem MageItems::Validate(const FMageItem& Item)
{
	const bool bValid = Item.Slot < EMageItemSlot::Count && Item.Rarity < EMageRarity::Count && Item.Level > 0 && Item.Level <= 100;
	return bValid ? Item : FMageItem();
}
