#include "MagePlayerState.h"
#include "MageCharacter.h"
#include "MageHuntingZone.h"
#include "MagePet.h"
#include "MagePlayerController.h"
#include "Net/UnrealNetwork.h"

AMagePlayerState::AMagePlayerState()
{
	Bag.SetNum(MageItems::BagSize);
	Stash.SetNum(MageItems::StashSize);
	Equipment.SetNum(MageItems::SlotCount);
	Trades.SetNum(static_cast<int32>(EMageTrade::Count));
	Food.SetNumZeroed(MageFood::KindCount);
}

void AMagePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMagePlayerState, MageLevel);
	DOREPLIFETIME(AMagePlayerState, Experience);
	DOREPLIFETIME(AMagePlayerState, Build);
	DOREPLIFETIME(AMagePlayerState, bRestored);
	DOREPLIFETIME(AMagePlayerState, Pet);
	DOREPLIFETIME(AMagePlayerState, Equipment);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Bag, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Stash, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Trades, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Food, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Gold, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Pets, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, PetFilter, COND_OwnerOnly);
}

void AMagePlayerState::AddExperience(int32 Amount, int32 MaxLevel)
{
	if (!HasAuthority() || Amount <= 0 || MageLevel >= MaxLevel)
	{
		return;
	}

	const int32 OldLevel = MageLevel;
	Experience += Amount;
	while (MageLevel < MaxLevel && Experience >= GetExperienceToNextLevel(MageLevel))
	{
		Experience -= GetExperienceToNextLevel(MageLevel);
		++MageLevel;
	}
	if (MageLevel >= MaxLevel)
	{
		Experience = 0;
	}

	if (AMageCharacter* Body = GetPawn<AMageCharacter>(); Body && MageLevel > OldLevel)
	{
		Body->RefreshStats(EMageRefill::Gained);
	}

	// Player states are otherwise sent only about once per second
	ForceNetUpdate();
}

void AMagePlayerState::Restore(int32 SavedLevel, int32 SavedExperience, const FMageBuild& SavedBuild,
	const TArray<FMageItem>& SavedBag, const TArray<FMageItem>& SavedEquipment, const TArray<FMageTradeProgress>& SavedTrades, const TArray<int32>& SavedFood,
	const TArray<EMagePetKind>& SavedPets, EMagePetKind SavedPet, const TArray<FMageItem>& SavedStash, int32 SavedGold, EMageRarity SavedPetFilter)
{
	if (!HasAuthority() || bRestored)
	{
		return;
	}

	// The file is on the player's computer, so it may contain anything
	bRestored = true;
	MageLevel = FMath::Clamp(SavedLevel, 1, 100);
	Experience = FMath::Clamp(SavedExperience, 0, GetExperienceToNextLevel(MageLevel) - 1);
	Build = SavedBuild;
	Build.Validate();
	for (int32 Index = 0; Index < Bag.Num() && Index < SavedBag.Num(); ++Index)
	{
		Bag[Index] = MageItems::Validate(SavedBag[Index]);
	}
	for (int32 Index = 0; Index < Stash.Num() && Index < SavedStash.Num(); ++Index)
	{
		Stash[Index] = MageItems::Validate(SavedStash[Index]);
	}
	for (int32 Index = 0; Index < Equipment.Num() && Index < SavedEquipment.Num(); ++Index)
	{
		const FMageItem Item = MageItems::Validate(SavedEquipment[Index]);
		Equipment[Index] = Item.IsPiece() && Item.Slot == static_cast<EMageItemSlot>(Index) ? Item : FMageItem();
	}
	for (int32 Index = 0; Index < Trades.Num() && Index < SavedTrades.Num(); ++Index)
	{
		Trades[Index].Level = FMath::Clamp(SavedTrades[Index].Level, 1, FMageTradeProgress::MaxLevel);
		Trades[Index].Experience = FMath::Clamp(SavedTrades[Index].Experience, 0, FMageTradeProgress::GetExperienceToNextLevel(Trades[Index].Level) - 1);
	}
	for (int32 Index = 0; Index < Food.Num() && Index < SavedFood.Num(); ++Index)
	{
		Food[Index] = FMath::Clamp(SavedFood[Index], 0, MageFood::MaxAmount);
	}
	Gold = FMath::Clamp(SavedGold, 0, MaxGold);
	for (const EMagePetKind Kind : SavedPets)
	{
		if (Kind < EMagePetKind::Count)
		{
			Pets.AddUnique(Kind);
		}
	}
	ChoosePet(SavedPet);
	SetPetFilter(SavedPetFilter);
	// Everyone has at least the first one
	AMagePet::Create(this);
	ForceNetUpdate();
}

EMageFood AMagePlayerState::GetNextDish() const
{
	for (const EMageFood Dish : MageFood::Dishes)
	{
		if (GetFood(Dish) > 0)
		{
			return Dish;
		}
	}
	return EMageFood::Count;
}

bool AMagePlayerState::CanCook(EMageFood Dish) const
{
	const EMageFood Ingredient = MageFood::GetIngredient(Dish);
	return Ingredient != EMageFood::Count && GetFood(Ingredient) >= MageFood::IngredientsPerDish && GetFood(Dish) < MageFood::MaxAmount;
}

bool AMagePlayerState::AddFood(EMageFood Kind, int32 Amount)
{
	int32& Current = Food[static_cast<int32>(Kind)];
	if (Current + Amount > MageFood::MaxAmount)
	{
		return false;
	}

	Current += Amount;
	ForceNetUpdate();
	return true;
}

bool AMagePlayerState::Cook(EMageFood Dish)
{
	if (!HasAuthority() || !CanCook(Dish))
	{
		return false;
	}

	Food[static_cast<int32>(MageFood::GetIngredient(Dish))] -= MageFood::IngredientsPerDish;
	Trades[static_cast<int32>(EMageTrade::Cooking)].Add(MageFood::CookingExperience);
	return AddFood(Dish, 1);
}

void AMagePlayerState::AddGold(int32 Amount)
{
	if (HasAuthority() && Amount > 0)
	{
		Gold += FMath::Min(Amount, MaxGold - Gold);
		ForceNetUpdate();
	}
}

bool AMagePlayerState::SpendGold(int32 Amount)
{
	if (!HasAuthority() || Amount < 0 || Gold < Amount)
	{
		return false;
	}

	Gold -= Amount;
	ForceNetUpdate();
	return true;
}

bool AMagePlayerState::CanBuy(EMageFood Dish) const
{
	return MageFood::GetIngredient(Dish) != EMageFood::Count && Gold >= MageFood::DishPrice && GetFood(Dish) < MageFood::MaxAmount;
}

bool AMagePlayerState::Buy(EMageFood Dish)
{
	return HasAuthority() && CanBuy(Dish) && SpendGold(MageFood::DishPrice) && AddFood(Dish, 1);
}

int32 AMagePlayerState::Sell(int32 BagIndex)
{
	const int32 Price = Bag.IsValidIndex(BagIndex) ? MageItems::GetPrice(Bag[BagIndex]) : 0;
	if (!HasAuthority() || Price <= 0)
	{
		return 0;
	}

	DestroyItem(BagIndex);
	AddGold(Price);
	return Price;
}

bool AMagePlayerState::TakeDish()
{
	const EMageFood Dish = GetNextDish();
	return HasAuthority() && Dish != EMageFood::Count && AddFood(Dish, -1);
}

void AMagePlayerState::UnlockPet(EMagePetKind Kind)
{
	if (!HasAuthority() || Kind >= EMagePetKind::Count || HasPet(Kind))
	{
		return;
	}

	Pets.Add(Kind);
	ChoosePet(Kind);
	if (AMagePlayerController* Player = Cast<AMagePlayerController>(GetOwner()))
	{
		Player->ClientPetFound(Kind);
	}
}

void AMagePlayerState::ChoosePet(EMagePetKind Kind)
{
	if (HasAuthority() && HasPet(Kind))
	{
		Pet = Kind;
		ForceNetUpdate();
	}
}

void AMagePlayerState::SetPetFilter(EMageRarity Worst)
{
	if (HasAuthority() && Worst < EMageRarity::Count)
	{
		PetFilter = Worst;
		ForceNetUpdate();
	}
}

int32 AMagePlayerState::CountPiecesFor(int32 Tier) const
{
	int32 Total = 0;
	for (const FMageItem& Item : Equipment)
	{
		Total += Item.IsPiece() && (Item.Tier >= Tier || (Item.Tier == Tier - 1 && Item.Rarity == EMageRarity::Legendary));
	}
	return Total;
}

bool AMagePlayerState::CanEnter(const AMageHuntingZone* Zone) const
{
	return Zone && (Zone->Tier <= 1 || (MageLevel >= Zone->GetRequiredLevel() && CountPiecesFor(Zone->Tier) == MageItems::SlotCount));
}

int32 AMagePlayerState::GetPower() const
{
	int32 Power = 0;
	for (const FMageItem& Item : Equipment)
	{
		Power += MageItems::GetPower(Item);
	}
	return Power;
}

bool AMagePlayerState::AddItem(const FMageItem& Item)
{
	if (Item.IsStack())
	{
		ForceNetUpdate();
		return MageItems::AddStack(Bag, Item);
	}

	const int32 Space = FindSpace(Item, EMageStorage::Bag);
	if (Space == INDEX_NONE)
	{
		return false;
	}

	Bag[Space] = Item;
	ForceNetUpdate();
	return true;
}

int32 AMagePlayerState::FindSpace(const FMageItem& Item, EMageStorage Storage) const
{
	if (Storage == EMageStorage::Equipment)
	{
		return Item.IsPiece() ? static_cast<int32>(Item.Slot) : INDEX_NONE;
	}
	const TArray<FMageItem>& Items = GetStorage(Storage);
	const int32 Stack = Items.IndexOfByPredicate([&Item](const FMageItem& Each) { return Each.StacksWith(Item) && Each.Amount < MageResources::StackSize; });
	return Stack != INDEX_NONE ? Stack : Items.IndexOfByPredicate([](const FMageItem& Each) { return Each.IsEmpty(); });
}

bool AMagePlayerState::CanMoveItem(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex) const
{
	const TArray<FMageItem>& Source = GetStorage(From);
	const TArray<FMageItem>& Target = GetStorage(To);
	if (!Source.IsValidIndex(FromIndex) || !Target.IsValidIndex(ToIndex) || Source[FromIndex].IsEmpty() || (From == To && FromIndex == ToIndex))
	{
		return false;
	}

	auto Fits = [](const FMageItem& Item, EMageStorage Storage, int32 Index)
	{
		return Storage != EMageStorage::Equipment || Item.IsEmpty() || (Item.IsPiece() && static_cast<int32>(Item.Slot) == Index);
	};
	return Fits(Source[FromIndex], To, ToIndex) && Fits(Target[ToIndex], From, FromIndex);
}

bool AMagePlayerState::MoveItem(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex)
{
	TArray<FMageItem>& Source = EditStorage(From);
	if (ToIndex == INDEX_NONE && Source.IsValidIndex(FromIndex))
	{
		// A stack may have to be split among several
		if (Source[FromIndex].IsStack() && From != To)
		{
			while (!Source[FromIndex].IsEmpty())
			{
				const int32 Space = FindSpace(Source[FromIndex], To);
				if (Space == INDEX_NONE || !MoveItem(From, FromIndex, To, Space))
				{
					return false;
				}
			}
			return true;
		}
		ToIndex = FindSpace(Source[FromIndex], To);
	}
	if (!HasAuthority() || !CanMoveItem(From, FromIndex, To, ToIndex))
	{
		return false;
	}

	FMageItem& Moved = Source[FromIndex];
	FMageItem& Target = EditStorage(To)[ToIndex];
	if (Moved.StacksWith(Target) && Target.Amount < MageResources::StackSize)
	{
		const int32 Joined = FMath::Min(Moved.Amount, MageResources::StackSize - Target.Amount);
		Target.Amount += Joined;
		Moved.Amount -= Joined;
		if (Moved.Amount <= 0)
		{
			Moved = FMageItem();
		}
	}
	else
	{
		Swap(Moved, Target);
	}
	if (From == EMageStorage::Equipment || To == EMageStorage::Equipment)
	{
		OnEquipmentChanged();
	}
	else
	{
		ForceNetUpdate();
	}
	return true;
}

bool AMagePlayerState::MoveAllItems(EMageStorage From, EMageStorage To)
{
	if (!HasAuthority() || From == To || From == EMageStorage::Equipment || To == EMageStorage::Equipment)
	{
		return false;
	}

	// Without spaces left, a stack may still fit in another one
	bool bAll = true;
	for (int32 Index = 0; Index < GetStorage(From).Num(); ++Index)
	{
		bAll &= GetStorage(From)[Index].IsEmpty() || MoveItem(From, Index, To);
	}
	return bAll;
}

void AMagePlayerState::SortItems(EMageStorage Storage)
{
	if (HasAuthority() && Storage != EMageStorage::Equipment)
	{
		MageItems::Sort(EditStorage(Storage));
		ForceNetUpdate();
	}
}

void AMagePlayerState::DestroyItem(int32 BagIndex)
{
	if (Bag.IsValidIndex(BagIndex))
	{
		Bag[BagIndex] = FMageItem();
		ForceNetUpdate();
	}
}

bool AMagePlayerState::IsFusionMaterial(int32 MainIndex, bool bMainWorn, int32 BagIndex) const
{
	const TArray<FMageItem>& From = bMainWorn ? Equipment : Bag;
	if (!From.IsValidIndex(MainIndex) || !MageItems::CanBeFused(From[MainIndex]) || !Bag.IsValidIndex(BagIndex) || (!bMainWorn && BagIndex == MainIndex))
	{
		return false;
	}
	const FMageItem& Material = Bag[BagIndex];
	return Material.IsPiece() && Material.Slot == From[MainIndex].Slot && Material.Rarity == From[MainIndex].Rarity && Material.Tier == From[MainIndex].Tier;
}

bool AMagePlayerState::CanFuse(int32 MainIndex, bool bMainWorn, const TArray<int32>& Materials) const
{
	if (Materials.Num() != MageItems::FusionMaterials)
	{
		return false;
	}
	for (int32 Index = 0; Index < Materials.Num(); ++Index)
	{
		if (Materials.Find(Materials[Index]) != Index || !IsFusionMaterial(MainIndex, bMainWorn, Materials[Index]))
		{
			return false;
		}
	}
	return true;
}

TOptional<bool> AMagePlayerState::Fuse(int32 MainIndex, bool bMainWorn, const TArray<int32>& Materials, float Roll)
{
	if (!HasAuthority() || !CanFuse(MainIndex, bMainWorn, Materials))
	{
		return {};
	}

	FMageItem& Main = (bMainWorn ? Equipment : Bag)[MainIndex];
	FMageTradeProgress& Crafting = Trades[static_cast<int32>(EMageTrade::Crafting)];
	const bool bWorked = Roll < MageItems::GetFusionChance(Main.Rarity, Crafting.Level);
	Crafting.Add(MageItems::GetFusionExperience(Main.Rarity));
	for (const int32 Material : Materials)
	{
		Bag[Material] = FMageItem();
	}
	if (bWorked)
	{
		Main = MageItems::GetFused(Main);
	}
	OnEquipmentChanged();
	return bWorked;
}

bool AMagePlayerState::CanLevelUpItem(int32 Index, bool bWorn) const
{
	const TArray<FMageItem>& From = bWorn ? Equipment : Bag;
	return From.IsValidIndex(Index) && MageItems::CanLevelUp(From[Index])
		&& CountResource(MageItems::GetMaterial(From[Index].Slot), From[Index].Tier) >= MageItems::GetLevelUpCost(From[Index].Level);
}

bool AMagePlayerState::LevelUpItem(int32 Index, bool bWorn)
{
	if (!HasAuthority() || !CanLevelUpItem(Index, bWorn))
	{
		return false;
	}

	FMageItem& Item = (bWorn ? Equipment : Bag)[Index];
	MageItems::TakeResource(Bag, MageItems::GetMaterial(Item.Slot), Item.Tier, MageItems::GetLevelUpCost(Item.Level));
	Item = MageItems::GetLeveledUp(Item);
	OnEquipmentChanged();
	return true;
}

bool AMagePlayerState::CanRefine(EMageTrade Refining, int32 Tier) const
{
	const EMageResource Refined = MageResources::GetRefined(Refining);
	if (Refined == EMageResource::Count || CountResource(MageResources::GetRaw(Refining), Tier) < MageResources::RawPerTry)
	{
		return false;
	}

	// What is spent may leave the space that the result needs
	TArray<FMageItem> Copy = Bag;
	return MageItems::TakeResource(Copy, MageResources::GetRaw(Refining), Tier, MageResources::RawPerTry)
		&& MageItems::AddStack(Copy, FMageItem::MakeStack(Refined, Tier, 1));
}

TOptional<bool> AMagePlayerState::Refine(EMageTrade Refining, int32 Tier, float Roll)
{
	if (!HasAuthority() || !CanRefine(Refining, Tier))
	{
		return {};
	}

	const bool bWorked = Roll < MageResources::GetRefiningChance(GetTrade(Refining).Level);
	MageItems::TakeResource(Bag, MageResources::GetRaw(Refining), Tier, MageResources::RawPerTry);
	if (bWorked)
	{
		MageItems::AddStack(Bag, FMageItem::MakeStack(MageResources::GetRefined(Refining), Tier, 1));
	}
	AddTradeExperience(Refining, MageResources::RefiningExperience);
	return bWorked;
}

void AMagePlayerState::AddTradeExperience(EMageTrade Trade, int32 Amount)
{
	if (HasAuthority() && Trade < EMageTrade::Count)
	{
		Trades[static_cast<int32>(Trade)].Add(Amount);
		ForceNetUpdate();
	}
}

void AMagePlayerState::OnEquipmentChanged()
{
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->RefreshStats(EMageRefill::None);
	}
	ForceNetUpdate();
}
