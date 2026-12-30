#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MageHUD.generated.h"

class AMageCharacter;
class AMageLoot;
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
	/** Only next to a crafting station */
	Fusion,
	/** Only next to a cooking station */
	Cooking,
	/** Only next to the stash */
	Stash
};

/** Creates the screen interface, and draws by itself what is tied to the world or only appears for a moment */
UCLASS()
class AMageHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

	EMagePanel GetPanel() const { return Panel; }

	/** Whether the pieces are on screen: alone, or with the station they can be taken to */
	bool IsBagOpen() const { return Panel == EMagePanel::Inventory || Panel == EMagePanel::Fusion || Panel == EMagePanel::Stash; }

	/** Whether the window on the right is open, in any of its tabs */
	bool IsWindowOpen() const { return IsBagOpen() || Panel == EMagePanel::Cosmetics; }

	/** Line that appears for a few seconds, e.g. when finding something */
	void ShowNotice(const FString& Text, const FLinearColor& Color);

	/** Opens it, or closes it if it was already open. Also a console command */
	UFUNCTION(Exec)
	void TogglePanel(EMagePanel NewPanel);

	/** Chooses the piece to be improved at the crafting station, from the bag or from what is worn. Also a console command */
	UFUNCTION(Exec)
	void ChoosePiece(int32 Index, bool bWorn);

	/** INDEX_NONE if none was chosen */
	int32 GetMainIndex() const { return MainIndex; }
	bool IsMainWorn() const { return bMainWorn; }

	/** Piece on the ground whose name is at that point of the screen, or null */
	AMageLoot* FindLootAt(const FVector2D& Screen) const;

	/** Center of the name of the piece closest to the player. False if there is none */
	bool FindClosestLootName(FVector2D& OutScreen) const;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);
	void DrawCentered(const FString& Text, const FLinearColor& Color, float Y, float Scale, float Center = 0.5f);
	void DrawLevelUp(const AMageCharacter* Player);
	void DrawAltar(const AMageCharacter* Player);
	void DrawLootNames();
	void DrawNotices();
	void DrawBoss(const AMageCharacter* Player);
	void DrawStation(const FString& Name, EMagePanel StationPanel, bool bNear);

	/** Where each name was drawn in the last frame, to know which one is clicked */
	struct FLootName
	{
		TWeakObjectPtr<AMageLoot> Loot;
		FBox2D Area;
	};
	TArray<FLootName> LootNames;

	struct FNotice
	{
		FString Text;
		FLinearColor Color;
		double Time;
	};
	TArray<FNotice> Notices;

	TSharedPtr<SMageHud> Widget;

	EMagePanel Panel = EMagePanel::None;

	int32 MainIndex = INDEX_NONE;
	bool bMainWorn = false;

	/** Zero until the level is known, to notice when it goes up */
	int32 LastLevel = 0;

	double LevelUpTime = -100.0;
};
