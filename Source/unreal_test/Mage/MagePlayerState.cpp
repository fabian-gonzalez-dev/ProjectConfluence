#include "MagePlayerState.h"
#include "MageCharacter.h"
#include "Net/UnrealNetwork.h"

AMagePlayerState::AMagePlayerState()
{
	Bag.SetNum(MageItems::BagSize);
	Equipment.SetNum(MageItems::SlotCount);
}

void AMagePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMagePlayerState, MageLevel);
	DOREPLIFETIME(AMagePlayerState, Experience);
	DOREPLIFETIME(AMagePlayerState, MageClass);
	DOREPLIFETIME(AMagePlayerState, bRestored);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Bag, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMagePlayerState, Equipment, COND_OwnerOnly);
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
	const TArray<FMageItem>& SavedBag, const TArray<FMageItem>& SavedEquipment)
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
	for (int32 Index = 0; Index < Equipment.Num() && Index < SavedEquipment.Num(); ++Index)
	{
		const FMageItem Item = MageItems::Validate(SavedEquipment[Index]);
		Equipment[Index] = Item.Slot == static_cast<EMageItemSlot>(Index) ? Item : FMageItem();
	}
	ForceNetUpdate();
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
	FMageItem* Space = Bag.FindByPredicate([](const FMageItem& Each) { return Each.IsEmpty(); });
	if (!Space)
	{
		return false;
	}

	*Space = Item;
	ForceNetUpdate();
	return true;
}

void AMagePlayerState::Equip(int32 BagIndex)
{
	if (Bag.IsValidIndex(BagIndex) && !Bag[BagIndex].IsEmpty())
	{
		Swap(Bag[BagIndex], Equipment[static_cast<int32>(Bag[BagIndex].Slot)]);
		OnEquipmentChanged();
	}
}

void AMagePlayerState::Unequip(EMageItemSlot Slot)
{
	const int32 Index = static_cast<int32>(Slot);
	if (Equipment.IsValidIndex(Index) && !Equipment[Index].IsEmpty() && AddItem(Equipment[Index]))
	{
		Equipment[Index] = FMageItem();
		OnEquipmentChanged();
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

void AMagePlayerState::OnEquipmentChanged()
{
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->RefreshStats(EMageRefill::None);
	}
	ForceNetUpdate();
}
