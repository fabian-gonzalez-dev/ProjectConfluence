#include "MagePlayerState.h"
#include "MageCharacter.h"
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
	DOREPLIFETIME(AMagePlayerState, MageClass);
	DOREPLIFETIME(AMagePlayerState, bRestored);
	DOREPLIFETIME(AMagePlayerState, Pet);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Bag, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Equipment, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Stash, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Trades, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Food, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Pets, COND_OwnerOnly);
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

void AMagePlayerState::Restore(int32 SavedLevel, int32 SavedExperience, EMageClass SavedClass,
	const TArray<FMageItem>& SavedBag, const TArray<FMageItem>& SavedEquipment, const TArray<FMageTradeProgress>& SavedTrades, const TArray<int32>& SavedFood,
	const TArray<EMagePetKind>& SavedPets, EMagePetKind SavedPet, const TArray<FMageItem>& SavedStash)
{
	if (!HasAuthority() || bRestored)
	{
		return;
	}

	// The file is on the player's computer, so it may contain anything
	bRestored = true;
	MageLevel = FMath::Clamp(SavedLevel, 1, 100);
	Experience = FMath::Clamp(SavedExperience, 0, GetExperienceToNextLevel(MageLevel) - 1);
	MageClass = SavedClass < EMageClass::Count ? SavedClass : EMageClass::Fire;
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
		Equipment[Index] = Item.Slot == static_cast<EMageItemSlot>(Index) ? Item : FMageItem();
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
	for (const EMagePetKind Kind : SavedPets)
	{
		if (Kind < EMagePetKind::Count)
		{
			Pets.AddUnique(Kind);
		}
	}
	ChoosePet(SavedPet);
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
	return Storage == EMageStorage::Equipment ? static_cast<int32>(Item.Slot)
		: GetStorage(Storage).IndexOfByPredicate([](const FMageItem& Each) { return Each.IsEmpty(); });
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
		return Storage != EMageStorage::Equipment || Item.IsEmpty() || static_cast<int32>(Item.Slot) == Index;
	};
	return Fits(Source[FromIndex], To, ToIndex) && Fits(Target[ToIndex], From, FromIndex);
}

bool AMagePlayerState::MoveItem(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex)
{
	TArray<FMageItem>& Source = EditStorage(From);
	if (ToIndex == INDEX_NONE && Source.IsValidIndex(FromIndex))
	{
		ToIndex = FindSpace(Source[FromIndex], To);
	}
	if (!HasAuthority() || !CanMoveItem(From, FromIndex, To, ToIndex))
	{
		return false;
	}

	Swap(Source[FromIndex], EditStorage(To)[ToIndex]);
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
	return !Material.IsEmpty() && Material.Slot == From[MainIndex].Slot && Material.Rarity == From[MainIndex].Rarity;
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

void AMagePlayerState::OnEquipmentChanged()
{
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->RefreshStats(EMageRefill::None);
	}
	ForceNetUpdate();
}
