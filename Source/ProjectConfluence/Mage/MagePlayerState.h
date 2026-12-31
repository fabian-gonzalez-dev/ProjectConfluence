#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MageClasses.h"
#include "MageFood.h"
#include "MageItems.h"
#include "MagePets.h"
#include "MageTrades.h"
#include "MagePlayerState.generated.h"

class AMageHuntingZone;

/** Level, experience and equipment. Kept here because it survives a respawn and every player can see it */
UCLASS()
class AMagePlayerState : public APlayerState
{
	GENERATED_BODY()

public:

	AMagePlayerState();

	int32 GetMageLevel() const { return MageLevel; }

	/** Within the current level: goes back to zero when leveling up */
	int32 GetExperience() const { return Experience; }

	static int32 GetExperienceToNextLevel(int32 Level) { return 50 * Level; }

	/** Server only. Can go up several levels at once, but never above the maximum */
	void AddExperience(int32 Amount, int32 MaxLevel);

	/** Server only. Puts back what the player had saved on their computer */
	void Restore(int32 SavedLevel, int32 SavedExperience, const FMageBuild& SavedBuild,
		const TArray<FMageItem>& SavedBag = {}, const TArray<FMageItem>& SavedEquipment = {}, const TArray<FMageTradeProgress>& SavedTrades = {}, const TArray<int32>& SavedFood = {},
		const TArray<EMagePetKind>& SavedPets = {}, EMagePetKind SavedPet = EMagePetKind::LittleSlime, const TArray<FMageItem>& SavedStash = {},
		int32 SavedGold = 0, EMageRarity SavedPetFilter = EMageRarity::Common);

	/** Until then there is nothing worth saving, and doing it would erase the progress */
	bool IsRestored() const { return bRestored; }

	/** Copy of the one of the body, so that its owner can save it */
	const FMageBuild& GetBuild() const { return Build; }
	void SetBuild(const FMageBuild& NewBuild) { Build = NewBuild; }

	/** Always of the same size: the spaces without a piece are empty items */
	const TArray<FMageItem>& GetBag() const { return Bag; }

	/** Indexed by EMageItemSlot */
	const TArray<FMageItem>& GetEquipment() const { return Equipment; }

	/** Like the bag, but it stays in the city */
	const TArray<FMageItem>& GetStash() const { return Stash; }

	const TArray<FMageItem>& GetStorage(EMageStorage Storage) const
	{
		return Storage == EMageStorage::Equipment ? Equipment : Storage == EMageStorage::Stash ? Stash : Bag;
	}

	/** Where a piece goes when no space was chosen: worn, in its slot, and otherwise in the first empty one. INDEX_NONE if it is full */
	int32 FindSpace(const FMageItem& Item, EMageStorage Storage) const;

	/** Whether both spaces exist and what is in each one can be in the other. Two stacks of the same resource are joined instead */
	bool CanMoveItem(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex) const;

	/** Improvement given by the piece worn in a slot, or zero */
	float GetBonus(EMageItemSlot Slot) const { return MageItems::GetValue(Equipment[static_cast<int32>(Slot)]); }

	/** How many of the pieces worn are good enough for the zone of a tier: legendary ones of the tier before, or any of that tier or a
	 *  higher one, so that wearing what is found there does not close the way back */
	int32 CountPiecesFor(int32 Tier) const;

	/** Whether the player has the level and the equipment that a zone asks for. The first one asks for nothing */
	bool CanEnter(const AMageHuntingZone* Zone) const;

	/** Sum of all the pieces worn */
	int32 GetPower() const;

	/** Indexed by EMageTrade */
	const TArray<FMageTradeProgress>& GetTrades() const { return Trades; }
	const FMageTradeProgress& GetTrade(EMageTrade Trade) const { return Trades[static_cast<int32>(Trade)]; }

	/** Whether that piece of the bag can be spent to improve the main one: another one of the same kind, rarity and tier */
	bool IsFusionMaterial(int32 MainIndex, bool bMainWorn, int32 BagIndex) const;

	/** Whether these are exactly the pieces that a fusion takes, without repeating any */
	bool CanFuse(int32 MainIndex, bool bMainWorn, const TArray<int32>& Materials) const;

	/** Whether that piece can go up a level with the resources in the bag */
	bool CanLevelUpItem(int32 Index, bool bWorn) const;

	/** In the bag */
	int32 CountResource(EMageResource Resource, int32 Tier) const { return MageItems::CountResource(Bag, Resource, Tier); }

	/** Whether there are enough raw resources in the bag for one try, and room for the result */
	bool CanRefine(EMageTrade Refining, int32 Tier) const;

	/** Whether the whole stack would fit in the bag */
	bool HasRoomFor(const FMageItem& Stack) const { TArray<FMageItem> Copy = Bag; return MageItems::AddStack(Copy, Stack); }

	/** Amounts, indexed by EMageFood */
	const TArray<int32>& GetFood() const { return Food; }
	int32 GetFood(EMageFood Kind) const { return Food[static_cast<int32>(Kind)]; }

	/** The dish that would be eaten now, or Count if there is none */
	EMageFood GetNextDish() const;

	bool CanCook(EMageFood Dish) const;

	/** What is spent at the shop. Obtained from monsters and by selling */
	int32 GetGold() const { return Gold; }
	static constexpr int32 MaxGold = 999999999;

	/** Whether the shop has it, they can pay for it and they can carry it */
	bool CanBuy(EMageFood Dish) const;

	/** Every one they have, in the order they got them */
	const TArray<EMagePetKind>& GetPets() const { return Pets; }
	bool HasPet(EMagePetKind Kind) const { return Pets.Contains(Kind); }

	/** The one that is following them */
	EMagePetKind GetPet() const { return Pet; }

	/** The worst rarity that the pet picks up. The same for all of them. Only its owner knows it */
	EMageRarity GetPetFilter() const { return PetFilter; }

	bool HasSpace() const { return Bag.ContainsByPredicate([](const FMageItem& Item) { return Item.IsEmpty(); }); }

	// Server only
	/** False if they cannot carry more */
	bool AddFood(EMageFood Kind, int32 Amount);
	bool Cook(EMageFood Dish);
	void AddGold(int32 Amount);
	/** False if there is not enough */
	bool SpendGold(int32 Amount);
	bool Buy(EMageFood Dish);
	/** A piece or a whole stack. Returns the gold obtained, or zero if there was nothing */
	int32 Sell(int32 BagIndex);
	/** Spends a dish. False if there is none */
	bool TakeDish();

	/** The new one starts following them. Does nothing if they already have it, or with Count */
	void UnlockPet(EMagePetKind Kind);
	/** Only among those they have */
	void ChoosePet(EMagePetKind Kind);
	void SetPetFilter(EMageRarity Worst);

	/** Materials are spaces of the bag. Roll goes from 0 to 1. Returns whether it worked, or nothing if it could not be tried.
	 *  The main piece is never lost */
	TOptional<bool> Fuse(int32 MainIndex, bool bMainWorn, const TArray<int32>& Materials, float Roll);

	/** Spends the refined resources of its tier. False if it could not be done */
	bool LevelUpItem(int32 Index, bool bWorn);

	/** Roll goes from 0 to 1. The raw resources are spent and it teaches whether it works or not. Nothing if it could not be tried */
	TOptional<bool> Refine(EMageTrade Refining, int32 Tier, float Roll);

	void AddTradeExperience(EMageTrade Trade, int32 Amount);

	/** False if the bag is full. A stack is added to those that are already there, all of it or nothing */
	bool AddItem(const FMageItem& Item);
	/** What was there takes its place. Without a ToIndex it goes where FindSpace says. False if it cannot be there */
	bool MoveItem(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex = INDEX_NONE);
	/** Between the bag and the stash, in order, into the empty spaces. False if some did not fit */
	bool MoveAllItems(EMageStorage From, EMageStorage To);
	/** Only the bag and the stash: what is worn has its own places */
	void SortItems(EMageStorage Storage);
	void DestroyItem(int32 BagIndex);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:

	void OnEquipmentChanged();
	TArray<FMageItem>& EditStorage(EMageStorage Storage) { return const_cast<TArray<FMageItem>&>(GetStorage(Storage)); }

	/** Everyone sees it on the body */
	UPROPERTY(Replicated)
	TArray<FMageItem> Equipment;

	// Only sent to their owner
	UPROPERTY(Replicated)
	TArray<FMageItem> Bag;

	UPROPERTY(Replicated)
	TArray<FMageItem> Stash;

	UPROPERTY(Replicated)
	TArray<int32> Food;

	UPROPERTY(Replicated)
	int32 Gold = 0;

	UPROPERTY(Replicated)
	EMageRarity PetFilter = EMageRarity::Common;

	UPROPERTY(Replicated)
	TArray<FMageTradeProgress> Trades;

	UPROPERTY(Replicated, VisibleAnywhere, Category="Mage")
	int32 MageLevel = 1;

	UPROPERTY(Replicated, VisibleAnywhere, Category="Mage")
	int32 Experience = 0;

	UPROPERTY(Replicated)
	FMageBuild Build;

	UPROPERTY(Replicated)
	TArray<EMagePetKind> Pets = { EMagePetKind::LittleSlime };

	UPROPERTY(Replicated)
	EMagePetKind Pet = EMagePetKind::LittleSlime;

	UPROPERTY(Replicated)
	bool bRestored = false;
};
