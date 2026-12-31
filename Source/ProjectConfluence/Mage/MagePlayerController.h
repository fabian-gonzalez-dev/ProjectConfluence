#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MageClasses.h"
#include "MageFood.h"
#include "MageItems.h"
#include "MageTrades.h"
#include "MagePlayerController.generated.h"

class AMageCharacter;
class AMageHuntingZone;
class AMageLoot;
class AMagePortal;
class AMageResourceNode;
class UMageSaveGame;
enum class EMagePanel : uint8;

/** Keeps the cursor visible while playing, since it is used to aim */
UCLASS()
class AMagePlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	AMagePlayerController();

	/** Moves the camera closer (positive) or farther (negative), in mouse wheel steps */
	void ZoomCamera(float Steps);

	/** Chosen camera distance. Kept here so that it survives a respawn */
	float GetCameraDistance() const { return CameraDistance; }

	/** Item is what the player sees there, so that a late move never takes another piece. Without a ToIndex it goes to the first
	 *  empty space, or to its slot if it is put on. The stash has to be nearby */
	UFUNCTION(Server, Reliable)
	void ServerMoveItem(EMageStorage From, int32 FromIndex, const FMageItem& Item, EMageStorage To, int32 ToIndex);

	/** Everything in the bag to the stash, or the other way around. What does not fit stays. The stash has to be nearby */
	UFUNCTION(Server, Reliable)
	void ServerMoveAllItems(bool bToStash);

	/** The bag or the stash, which has to be nearby */
	UFUNCTION(Server, Reliable)
	void ServerSortItems(EMageStorage Storage);

	UFUNCTION(Server, Reliable)
	void ServerDestroyItem(int32 BagIndex);

	UFUNCTION(Server, Reliable)
	void ServerChoosePet(EMagePetKind Kind);

	UFUNCTION(Server, Reliable)
	void ServerSetPetFilter(EMageRarity Worst);

	UFUNCTION(Server, Reliable)
	void ServerPickUp(AMageLoot* Loot);

	/** Materials are spaces of the bag. Main and Spent are what the player sees in each place, so that a late click never spends
	 *  other pieces. Needs a crafting station nearby */
	UFUNCTION(Server, Reliable)
	void ServerFuse(int32 MainIndex, bool bMainWorn, const FMageItem& Main, const TArray<int32>& Materials, const TArray<FMageItem>& Spent);

	UFUNCTION(Client, Reliable)
	void ClientFused(bool bWorked, const FMageItem& Main);

	/** Main is what the player sees there. Needs a crafting station nearby and its resources in the bag */
	UFUNCTION(Server, Reliable)
	void ServerLevelUp(int32 Index, bool bWorn, const FMageItem& Main);

	UFUNCTION(Client, Reliable)
	void ClientLeveledUp(const FMageItem& Item);

	/** Once, or until there is nothing left to refine. Needs the station of that skill nearby */
	UFUNCTION(Server, Reliable)
	void ServerRefine(EMageTrade Refining, int32 Tier, bool bAll);

	UFUNCTION(Client, Reliable)
	void ClientRefined(EMageTrade Refining, int32 Tier, int32 Made, int32 Failed);

	/** Has to be close */
	UFUNCTION(Server, Reliable)
	void ServerGather(AMageResourceNode* Node);

	/** Opens the window where the hunting zone is chosen. It closes by walking away */
	void OpenTravel();

	/** Needs a portal with a choice nearby, and what the zone asks for */
	UFUNCTION(Server, Reliable)
	void ServerTravelTo(AMageHuntingZone* Zone);

	/** Through a portal that always leads to the same place. Has to be close */
	UFUNCTION(Server, Reliable)
	void ServerUsePortal(AMagePortal* Portal);

	/** Needs a cooking station nearby */
	UFUNCTION(Server, Reliable)
	void ServerCook(EMageFood Dish);

	/** Needs the shop nearby, like the next one */
	UFUNCTION(Server, Reliable)
	void ServerBuy(EMageFood Dish);

	/** Item is what the player sees there, so that a late click never sells another piece */
	UFUNCTION(Server, Reliable)
	void ServerSell(int32 BagIndex, const FMageItem& Item);

	UFUNCTION(Client, Reliable)
	void ClientSold(const FMageItem& Item, int32 Price);

	UFUNCTION(Client, Reliable)
	void ClientFoodFound(EMageFood Food);

	UFUNCTION(Client, Reliable)
	void ClientItemFound(const FMageItem& Item);

	UFUNCTION(Client, Reliable)
	void ClientPetFound(EMagePetKind Kind);

	UFUNCTION(Client, Unreliable)
	void ClientWarn(const FString& Text);

	/** Testing aid, only for the host and never in the final game. In the console: GiveItem Staff Legendary 10, or with a tier at the end */
	UFUNCTION(Exec)
	void GiveItem(EMageItemSlot Slot, EMageRarity Rarity, int32 Level, int32 Tier = 1);

	/** The same for resources. E.g. GiveResource Ore 100 */
	UFUNCTION(Exec)
	void GiveResource(EMageResource Resource, int32 Amount, int32 Tier = 1);

	/** Testing aid too: the level and the legendary pieces that the zone of that tier asks for, already worn. E.g. ReadyForTier 2 */
	UFUNCTION(Exec)
	void ReadyForTier(int32 Tier);

	/** The same for food. E.g. GiveFood RawChicken 4 */
	UFUNCTION(Exec)
	void GiveFood(EMageFood Food, int32 Amount);

	/** And for gold. E.g. GiveGold 500 */
	UFUNCTION(Exec)
	void GiveGold(int32 Amount);

	/** Testing aid, never in the final game. Clicks on the closest name: a piece on the ground, a station, the altar, a portal or a place to gather */
	UFUNCTION(Exec)
	void ClickName();

	/** What a click on its name does: picks up a piece, opens the window of a station, uses the altar or a portal, or starts gathering.
	 *  If it is too far away, the mage walks there first, except for a piece */
	void Interact(AActor* Actor);

	virtual void Tick(float DeltaSeconds) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	/** Server only. Chosen class, kept here so that it survives a respawn */
	EMageClass MageClass = EMageClass::Fire;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraDistance = 1100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MinCameraDistance = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MaxCameraDistance = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraZoomStep = 120.0f;

private:

	bool CanUseStash() const;
	bool CanUseShop() const;

	/** Interacts with what has its name at that point of the screen. False if there is nothing */
	bool ClickNameAt(const FVector2D& Screen);

	void OnEat();

	/** Goes on towards WalkTarget, until it arrives or the player moves by themselves */
	void Walk(AMageCharacter* Body);

	/** Direction to walk in, around whatever is in the way. Zero if there is no way out */
	FVector FindWay(const AMageCharacter* Body, const FVector& Goal);
	void OnPanelKey(EMagePanel Panel);

	/** Name of the file. It can be changed with -MageSave=Name, e.g. to play as two people on one computer */
	FString GetSaveSlot() const;
	void LoadProgress();

	/** Only writes if something changed */
	void SaveProgress();

	/** The progress travels with each player, so the server trusts what they bring */
	UFUNCTION(Server, Reliable)
	void ServerRestoreProgress(int32 Level, int32 Experience, EMageClass SavedClass, const TArray<FMageItem>& Bag, const TArray<FMageItem>& Equipment,
		const TArray<FMageTradeProgress>& Trades, const TArray<int32>& Food, const TArray<EMagePetKind>& Pets, EMagePetKind Pet,
		const TArray<FMageItem>& Stash, int32 Gold, EMageRarity PetFilter);

	UPROPERTY(Transient)
	TObjectPtr<UMageSaveGame> Progress;

	/** Station, altar, portal or place to gather whose name was clicked from far away */
	TWeakObjectPtr<AActor> WalkTarget;

	/** Side by which the current obstacle is being avoided: 1, -1, or 0 if there is none */
	int32 WalkSide = 0;

	/** Closest it has been to the target, and when, to give up if it gets stuck */
	double WalkClosest = 0.0;
	double WalkClosestTime = 0.0;
};
