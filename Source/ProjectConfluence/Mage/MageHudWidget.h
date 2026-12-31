#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "MageClasses.h"
#include "MageFood.h"
#include "MageItems.h"
#include "MagePets.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class AMageAltar;
class AMageCharacter;
class AMageHUD;
class AMageHuntingZone;
class AMagePlayerController;
class AMagePlayerState;
class FMageItemDrag;
class SButton;
enum class EMagePanel : uint8;

/**
 *  Screen interface: life and mana on the left, abilities in the center and menu buttons on the right.
 *  Everything is read from the player every frame, so nothing has to notify it.
 */
class SMageHud : public SCompoundWidget
{
public:

	SLATE_BEGIN_ARGS(SMageHud) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMageHUD* InHUD);

	/** How much of the width of the screen the windows on the right take, from 0 to 1 */
	float GetCoveredFraction() const;

	virtual void Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds) override;

private:

	TSharedRef<SWidget> MakeOrb(const FText& Label, const FLinearColor& Color, const FGameplayAttribute& Current, const FGameplayAttribute& Max);
	TSharedRef<SWidget> MakeSlot(EMageAbilitySlot Slot);
	/** The next dish, next to the abilities */
	TSharedRef<SWidget> MakeMealSlot();
	TSharedRef<SWidget> MakeExperience();
	TSharedRef<SWidget> MakeButton(const FText& Label, const FText& Key, EMagePanel Panel);
	TSharedRef<SWidget> MakePanel(const FText& Title, EMagePanel Panel, const TSharedRef<SWidget>& Content, float Width = PanelWidth);
	/** The whole right side of the screen: inventory and cosmetics, one tab each */
	TSharedRef<SWidget> MakeWindow();
	TSharedRef<SWidget> MakeTab(const FText& Label, EMagePanel Panel);
	bool IsWindowOpen() const;
	/** How much of the abilities the window would cover, on screens that are not wide */
	float GetWindowOverlap() const;
	TSharedRef<SWidget> MakeInventory();
	/** Everything worn, placed like on a body, and the food */
	TSharedRef<SWidget> MakeEquipment();
	TSharedRef<SWidget> MakeFoodCell(EMageFood Kind);
	TSharedRef<SWidget> MakeCosmetics();
	TSharedRef<SWidget> MakePetSkin(EMagePetKind Kind);
	/** The crafting station: a tab to go up a level and another one for the rarity */
	TSharedRef<SWidget> MakeCrafting();
	TSharedRef<SWidget> MakeUpgrade();
	/** Where the piece to be improved is dropped, or the resource it takes */
	TSharedRef<SWidget> MakeUpgradeSlot(bool bResource);
	/** With everything of it that is in the bag. Empty if it was not placed */
	FMageItem GetPlacedResource() const;
	bool CanUpgrade() const;
	FText DescribeUpgrade() const;
	TSharedRef<SWidget> MakeFusion();
	/** Where the piece to be improved is dropped, or with a Place from 0, one of its materials */
	TSharedRef<SWidget> MakeFusionSlot(int32 Place = INDEX_NONE);
	TSharedRef<SWidget> MakeCooking();
	/** The hunting zones, with what each one asks for */
	TSharedRef<SWidget> MakeTravel();
	TSharedRef<SWidget> MakeZone(int32 Tier);
	const AMageHuntingZone* FindZone(int32 Tier) const;

	/** What can be in each place of the altar */
	enum class EAltarNode : uint8
	{
		/** It still lacks some element */
		Hidden,
		/** An element can be added there */
		Free,
		NeedsLevel,
		/** Part of the element being added */
		New,
		/** One of the pairs that the element being added can form */
		Choice,
		Owned,
		/** The third element formed the other pair */
		Closed
	};
	struct FAltarNode
	{
		EAltarNode State = EAltarNode::Hidden;
		/** Count if it has no abilities yet */
		EMageClass Class = EMageClass::Count;
		FString Name;
		FLinearColor Color = FLinearColor(0.05f, 0.05f, 0.06f);
	};

	/** The elements as a triangle, and below, the button that is being changed or the element that is being added */
	TSharedRef<SWidget> MakeAltar();
	TSharedRef<SWidget> MakeAltarNode(int32 Index);
	TSharedRef<SWidget> MakeAbilityChoice();
	TSharedRef<SWidget> MakeElementChoice();
	FAltarNode GetAltarNode(int32 Index) const;
	void OnAltarNodePressed(int32 Index);
	FText DescribeAltarNode(int32 Index) const;
	FText DescribeAltarChoice() const;
	FText DescribeNewElement() const;
	/** With the element being added or changed */
	FMageBuild GetShownBuild() const;
	/** To add one more, when they already have that many */
	int32 GetElementLevel(int32 Elements) const;
	/** The one that the player is using, or one like any other */
	const AMageAltar& GetAltar() const;
	/** In gold, to change an element */
	int32 GetChangePrice() const;
	bool CanAddElement(int32 Corner) const;
	bool IsAddingElement() const { return AddingCorner != INDEX_NONE; }
	bool IsChangingElement() const { return ChangingCorner != INDEX_NONE; }
	bool IsChoosingElement() const { return IsAddingElement() || IsChangingElement(); }
	void StopChoosingElement();
	/** Whether what was chosen can be added, or can be changed and paid for */
	bool CanConfirmElement() const;
	void ConfirmElement();
	/** Next to an element, to put another one in its place */
	TSharedRef<SWidget> MakeChangeButton(int32 Corner);
	/** Adds or changes the element when the button has been held for long enough */
	void UpdateAltar(float DeltaSeconds);

	/** The window of the station of a refining skill */
	TSharedRef<SWidget> MakeRefining(EMageTrade Refining);
	TSharedRef<SWidget> MakeRecipe(EMageTrade Refining, int32 Tier);
	/** Icon, amount in the bag and name */
	TSharedRef<SWidget> MakeResource(EMageResource Resource, int32 Tier);
	TSharedRef<SWidget> MakeStash();
	/** The dishes to buy, and where to drop what is sold */
	TSharedRef<SWidget> MakeShop();
	/** A coin and how many the player has */
	TSharedRef<SWidget> MakeGold();
	/** Below the bag: a color for each rarity, to choose the worst one that the pet picks up */
	TSharedRef<SWidget> MakePetFilter();
	void SellItem(int32 BagIndex, const FMageItem& Item);
	/** All the spaces of the bag or the stash, with how many are used and the button that sorts them */
	TSharedRef<SWidget> MakeStorage(const FText& Label, EMageStorage Storage, int32 Size);
	void MoveAllItems(bool bToStash);
	void SortItems(EMageStorage Storage);
	/** A space where a piece can be. It can be dragged to another one */
	TSharedRef<SWidget> MakeCell(int32 Index, EMageStorage Storage);
	/** The figure of a piece on the color of its rarity, with its level */
	TSharedRef<SWidget> MakeItemLook(const TFunction<FMageItem()>& GetShown);
	/** The piece being dragged, under the cursor */
	TSharedRef<SWidget> MakeDragged();
	FMageItem GetItem(int32 Index, EMageStorage Storage) const;
	void OnCellPressed(const FPointerEvent& Event, int32 Index, EMageStorage Storage);
	/** To the station that is open. Without one it is put on or taken off */
	void SendItem(int32 Index, EMageStorage Storage);
	void DropItem(const FMageItemDrag& Dragged, EMageStorage Storage, int32 Index);
	/** The piece to be improved, or an empty one */
	FMageItem GetMainItem() const;
	/** The one placed there, or an empty one */
	FMageItem GetMaterial(int32 Place) const;
	/** Of the piece to be improved, from 0 to 1 */
	float GetFusionChance() const;
	void Fuse();
	bool IsCrafting() const;
	bool IsUpgrading() const;
	bool IsFusing() const;
	bool IsStashOpen() const;
	bool IsShopOpen() const;
	bool CanFuse() const;
	FText DescribeFusion() const;
	/** Card about what is under the cursor */
	TSharedRef<SWidget> MakeDetails();
	void DescribeItem(int32 Index, EMageStorage Storage);
	void DescribeStack(const FMageItem& Stack, EMageStorage Storage);
	void DescribeFood(EMageFood Kind);

	/** The icons are the files of Content/Mage/Icons */
	const FSlateBrush* GetIcon(const FString& Name) const;
	static FString GetItemIcon(EMageItemSlot Slot);
	static FString GetFoodIcon(EMageFood Kind);
	/** Of a piece or a stack */
	static FString GetIconName(const FMageItem& Item);
	static FString GetPetIcon(EMagePetKind Kind);
	static FString GetElementIcon(EMageClass Class);

	/** Every skill of the player: combat, gathering, refining and crafting */
	TSharedRef<SWidget> MakeSkills();
	TSharedRef<SWidget> MakeCombatSkills();
	TSharedRef<SWidget> MakeTrades(const FText& Title, const TArray<EMageTrade>& Shown);
	/** What its level gives */
	static FText DescribeTrade(EMageTrade Trade, int32 Level);
	FMageTradeProgress GetTrade(EMageTrade Trade) const;
	int32 CountResource(EMageResource Resource, int32 Tier) const;
	TSharedRef<SWidget> MakeCharacter();

	const AMageCharacter* GetPlayer() const;
	const AMagePlayerState* GetState() const;
	AMagePlayerController* GetController() const;
	int32 GetFood(EMageFood Kind) const;
	/** Count if there is none */
	EMageFood GetNextDish() const;
	FMageBuild GetBuild() const;
	/** The ability that a button casts now */
	FMageSlotInfo GetSlotInfo(EMageAbilitySlot Slot) const;
	float GetAttribute(const FGameplayAttribute& Attribute) const;
	bool CanPay(EMageAbilitySlot Slot) const;
	/** Zero right after casting and one when ready */
	float GetReadiness(EMageAbilitySlot Slot, float& OutRemaining) const;
	/** Whether the player is in a zone that no longer gives them experience */
	bool IsZoneCompleted() const;

	TWeakObjectPtr<AMageHUD> HUD;

	struct FCell
	{
		TSharedPtr<SWidget> Widget;
		int32 Index;
		EMageStorage Storage;
	};
	TArray<FCell> Cells;

	struct FFoodCell
	{
		TSharedPtr<SWidget> Widget;
		EMageFood Kind;
	};
	TArray<FFoodCell> FoodCells;

	/** The corners, the sides and the center */
	TSharedPtr<SWidget> AltarNodes[7];
	/** The button whose ability is being chosen */
	EMageAbilitySlot AltarSlot = EMageAbilitySlot::Basic;
	/** INDEX_NONE if no element is being added */
	int32 AddingCorner = INDEX_NONE;
	/** INDEX_NONE if no element is being changed */
	int32 ChangingCorner = INDEX_NONE;
	/** Count until they are chosen */
	EMageClass NewElement = EMageClass::Count;
	EMageClass NewJoined = EMageClass::Count;
	TSharedPtr<SButton> HoldButton;
	float HoldTime = 0.0f;
	/** It already added one, and has to be released before the next */
	bool bHoldSpent = false;

	/** What the card says. Without an anchor it is hidden */
	struct FDetails
	{
		TSharedPtr<SWidget> Anchor;
		FVector2f Position = FVector2f::ZeroVector;
		FText Title;
		FText Kind;
		FText Value;
		FText Comparison;
		FText Help;
		/** Of the title and the frame */
		FLinearColor Color = FLinearColor(0.6f, 0.6f, 0.6f);
		FLinearColor ComparisonColor = FLinearColor::White;
		FLinearColor Bright = FLinearColor::White;
		FLinearColor Soft = FLinearColor(0.6f, 0.6f, 0.65f);
	};
	FDetails Details;
	TSharedPtr<SWidget> DetailsCard;

	/** Belongs to the interface system, which forgets it when the button is released */
	TWeakPtr<FMageItemDrag> Drag;
	FVector2f DragPosition = FVector2f::ZeroVector;
	/** Smaller than any space, so that the highlight of the one below is seen */
	static constexpr float DraggedSize = 42.0f;

	static constexpr float WindowWidth = 640.0f;
	static constexpr float PanelWidth = 380.0f;
	/** Two columns. Wider, it would cover the abilities */
	static constexpr float SkillsWidth = 620.0f;
	/** Ten spaces, like the bag */
	static constexpr float StashWidth = 636.0f;
	static constexpr float CraftingWidth = 480.0f;
	static constexpr float TravelWidth = 640.0f;
	static constexpr float AltarWidth = 700.0f;
	/** Between the window and the panel of a station */
	static constexpr float PanelGap = 16.0f;
	static constexpr float DetailsWidth = 330.0f;

	TMap<FString, TSharedPtr<FSlateBrush>> Icons;
	/** Indexed by EMageRarity */
	TArray<FSlateRoundedBoxBrush> RarityFrames;

	FSlateRoundedBoxBrush Circle = FSlateRoundedBoxBrush(FLinearColor::White, 60.0f);
	FSlateRoundedBoxBrush Ring = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.85f), 64.0f, FLinearColor(0.35f, 0.3f, 0.2f), 3.0f);
	FSlateRoundedBoxBrush SlotFrame = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.85f), 10.0f, FLinearColor(0.35f, 0.3f, 0.2f), 2.0f);
	FSlateRoundedBoxBrush MainFrame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 10.0f, FLinearColor(1.0f, 0.8f, 0.1f), 4.0f);
	FSlateRoundedBoxBrush MaterialFrame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 10.0f, FLinearColor(0.75f, 0.45f, 0.12f), 3.0f);
	FSlateRoundedBoxBrush SlotFill = FSlateRoundedBoxBrush(FLinearColor::White, 8.0f);
	FSlateRoundedBoxBrush BarFill = FSlateRoundedBoxBrush(FLinearColor::White, 4.0f);
	FSlateRoundedBoxBrush PanelFrame = FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.015f, 0.025f, 0.94f), 12.0f, FLinearColor(0.35f, 0.3f, 0.2f), 2.0f);
	FSlateRoundedBoxBrush WindowFrame = FSlateRoundedBoxBrush(FLinearColor(0.012f, 0.012f, 0.018f, 0.97f), 0.0f, FLinearColor(0.35f, 0.3f, 0.2f), 3.0f);
	FSlateRoundedBoxBrush HighlightFrame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 10.0f, FLinearColor(0.85f, 0.85f, 0.85f), 2.0f);
	FSlateRoundedBoxBrush ActiveFrame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 8.0f, FLinearColor(0.85f, 0.65f, 0.25f), 3.0f);
	FSlateRoundedBoxBrush DetailsFrame = FSlateRoundedBoxBrush(FLinearColor::White, 8.0f);
	FSlateRoundedBoxBrush DetailsFill = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.015f), 6.0f);
	FSlateRoundedBoxBrush AltarBack = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f), 34.0f);
	FSlateRoundedBoxBrush AltarFill = FSlateRoundedBoxBrush(FLinearColor::White, 31.0f);
	FSlateRoundedBoxBrush AltarRing = FSlateRoundedBoxBrush(FLinearColor::Transparent, 34.0f, FLinearColor(0.35f, 0.3f, 0.2f), 3.0f);
	FSlateRoundedBoxBrush AltarChosenRing = FSlateRoundedBoxBrush(FLinearColor::Transparent, 34.0f, FLinearColor(1.0f, 0.65f, 0.05f), 5.0f);
	FSlateRoundedBoxBrush AltarCallRing = FSlateRoundedBoxBrush(FLinearColor::Transparent, 34.0f, FLinearColor(0.85f, 0.75f, 0.5f), 4.0f);
	FSlateRoundedBoxBrush AltarHoverRing = FSlateRoundedBoxBrush(FLinearColor::Transparent, 34.0f, FLinearColor::White, 4.0f);
	FSlateRoundedBoxBrush AltarLabel = FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.015f, 0.025f, 0.94f), 6.0f);
	FButtonStyle ButtonStyle;
};
