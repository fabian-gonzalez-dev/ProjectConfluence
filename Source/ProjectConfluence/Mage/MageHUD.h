#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MageHUD.generated.h"

class AMageCharacter;
class AMagePlayerState;
struct FMageItem;
enum class EMageStorage : uint8;
class IInputProcessor;
class SMageHud;

/** Windows on the right. Only one at a time */
UENUM()
enum class EMagePanel : uint8
{
	None,
	Inventory,
	/** The other tab of the inventory */
	Cosmetics,
	Skills,
	Character,
	/** Only next to a crafting station. Its two tabs, the first one is the one that opens */
	Upgrade,
	Fusion,
	/** Only next to a cooking station */
	Cooking,
	/** Only next to the stash */
	Stash,
	/** Only next to the shop */
	Shop,
	/** Only next to the station of each refining skill */
	Smelting,
	Woodworking,
	Weaving,
	Leatherworking,
	/** Only next to the portal of the city: the list of hunting zones */
	Travel,
	/** Only next to the altar: the elements and the ability of each button */
	Altar
};

/** Creates the screen interface, and draws by itself what is tied to the world or only appears for a moment */
UCLASS()
class AMageHUD : public AHUD
{
	GENERATED_BODY()

public:

	AMageHUD();

	virtual void DrawHUD() override;

	EMagePanel GetPanel() const { return Panel; }

	/** Whether the crafting station is open, in any of its tabs */
	bool IsCrafting() const { return Panel == EMagePanel::Upgrade || Panel == EMagePanel::Fusion; }

	/** Whether the pieces are on screen: alone, or with the station they can be taken to */
	bool IsBagOpen() const { return Panel == EMagePanel::Inventory || IsCrafting() || Panel == EMagePanel::Stash || Panel == EMagePanel::Shop; }

	/** Whether the window on the right is open, in any of its tabs */
	bool IsWindowOpen() const { return IsBagOpen() || Panel == EMagePanel::Cosmetics; }

	/** Line that appears for a few seconds, e.g. when finding something */
	void ShowNotice(const FString& Text, const FLinearColor& Color);

	/** Opens it, or closes it if it was already open. The piece to be improved stays when changing between the tabs of the station.
	 *  Also a console command */
	UFUNCTION(Exec)
	void TogglePanel(EMagePanel NewPanel);

	/** Closes whatever is open. False if there was nothing */
	bool ClosePanel();

	/** Chooses the piece to be improved at the crafting station, from the bag or from what is worn. The materials that no longer fit are taken out */
	void ChoosePiece(int32 Index, bool bWorn);

	/** Places what is in a space at the crafting station. To upgrade, a piece is always the one to be improved, and a stack its resource.
	 *  To fuse, the first piece is the one to be improved, and the next ones its materials.
	 *  If it was already placed, it is taken out. Also a console command */
	UFUNCTION(Exec)
	void PlacePiece(int32 Index, bool bWorn);

	/** Does nothing if it is not a material of the main piece. INDEX_NONE leaves the place empty */
	void SetMaterial(int32 Place, int32 BagIndex);
	void ClearMaterials();

	/** Whether a stack is what the piece to be improved needs to go up a level */
	bool IsUpgradeResource(const FMageItem& Stack) const;

	/** All the stacks of the bag that serve are placed at once */
	void SetResourcePlaced(bool bPlaced) { bResourcePlaced = bPlaced; }
	bool IsResourcePlaced() const { return bResourcePlaced; }

	/** The pieces placed at the station are still the same ones, wherever they are moved. Both spaces exchange what they have */
	void FollowMove(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex);
	/** Call it before the bag is sorted */
	void FollowSort();

	/** Spaces of the bag, one for each place of the station. INDEX_NONE in the empty ones */
	const TArray<int32>& GetMaterials() const { return Materials; }

	/** INDEX_NONE if none was chosen */
	int32 GetMainIndex() const { return MainIndex; }
	bool IsMainWorn() const { return bMainWorn; }

	/** Piece on the ground, station, altar, portal or place to gather whose name is at that point of the screen, or null */
	AActor* FindNamedAt(const FVector2D& Screen) const;

	/** Center of the name closest to the player. False if there is none */
	bool FindClosestName(FVector2D& OutScreen) const;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);
	void DrawCentered(const FString& Text, const FLinearColor& Color, float Y, float Scale, float Center = 0.5f);
	void DrawLevelUp(const AMageCharacter* Player);
	/** Names in the world that can be clicked */
	void DrawNames(const AMageCharacter* Player);
	void DrawName(AActor* Actor, const FString& Name, const FLinearColor& Color, const FVector& Location);
	void DrawNotices();
	void DrawGathering(const AMageCharacter* Player);
	void DrawBoss(const AMageCharacter* Player);

	/** The windows of the stations close by walking away */
	void CloseFarStation(const AMageCharacter* Player);

	/** Where each name was drawn in the last frame, to know which one is clicked */
	struct FDrawnName
	{
		TWeakObjectPtr<AActor> Actor;
		FBox2D Area;
	};
	TArray<FDrawnName> Names;

	struct FNotice
	{
		FString Text;
		FLinearColor Color;
		double Time;
	};
	TArray<FNotice> Notices;

	const AMagePlayerState* GetState() const;
	/** The piece to be improved, or an empty one */
	FMageItem GetMain() const;
	void PlaceForUpgrade(int32 Index, bool bWorn);

	TSharedPtr<SMageHud> Widget;
	TSharedPtr<IInputProcessor> CloseKey;

	EMagePanel Panel = EMagePanel::None;

	int32 MainIndex = INDEX_NONE;
	bool bMainWorn = false;
	TArray<int32> Materials;
	bool bResourcePlaced = false;

	/** Zero until the level is known, to notice when it goes up */
	int32 LastLevel = 0;

	double LevelUpTime = -100.0;
};
