#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "MageClasses.h"
#include "MageFood.h"
#include "MageItems.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class AMageCharacter;
class AMageHUD;
class AMagePlayerController;
class AMagePlayerState;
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

private:

	TSharedRef<SWidget> MakeOrb(const FText& Label, const FLinearColor& Color, const FGameplayAttribute& Current, const FGameplayAttribute& Max);
	TSharedRef<SWidget> MakeSlot(EMageAbilitySlot Slot);
	/** The next dish, next to the abilities */
	TSharedRef<SWidget> MakeMealSlot();
	TSharedRef<SWidget> MakeExperience();
	TSharedRef<SWidget> MakeButton(const FText& Label, const FText& Key, EMagePanel Panel);
	TSharedRef<SWidget> MakePanel(const FText& Title, EMagePanel Panel, const TSharedRef<SWidget>& Content);
	TSharedRef<SWidget> MakeInventory();
	TSharedRef<SWidget> MakeFusion();
	TSharedRef<SWidget> MakeCooking();
	/** Pieces worn and bag. Used in two windows */
	TSharedRef<SWidget> MakeItems();
	/** Space of the bag, or of the equipment if Slot is valid */
	TSharedRef<SWidget> MakeCell(int32 Index, bool bEquipment);
	FMageItem GetItem(int32 Index, bool bEquipment) const;
	FReply OnCellClicked(const FPointerEvent& Event, int32 Index, bool bEquipment);
	bool IsFusing() const;
	bool CanFuse() const;
	FText DescribeFusion() const;
	/** About the piece under the cursor */
	FText DescribeHoveredItem() const;
	TSharedRef<SWidget> MakeSkills();
	TSharedRef<SWidget> MakeCharacter();

	const AMageCharacter* GetPlayer() const;
	const AMagePlayerState* GetState() const;
	int32 GetFood(EMageFood Kind) const;
	/** Count if there is none */
	EMageFood GetNextDish() const;
	FMageClassInfo GetClass() const;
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
		bool bEquipment;
	};
	TArray<FCell> Cells;

	FSlateRoundedBoxBrush Circle = FSlateRoundedBoxBrush(FLinearColor::White, 60.0f);
	FSlateRoundedBoxBrush Ring = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.85f), 64.0f, FLinearColor(0.35f, 0.3f, 0.2f), 3.0f);
	FSlateRoundedBoxBrush SlotFrame = FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.85f), 10.0f, FLinearColor(0.35f, 0.3f, 0.2f), 2.0f);
	FSlateRoundedBoxBrush MainFrame = FSlateRoundedBoxBrush(FLinearColor::Transparent, 10.0f, FLinearColor(1.0f, 0.8f, 0.1f), 4.0f);
	FSlateRoundedBoxBrush SlotFill = FSlateRoundedBoxBrush(FLinearColor::White, 8.0f);
	FSlateRoundedBoxBrush BarFill = FSlateRoundedBoxBrush(FLinearColor::White, 4.0f);
	FSlateRoundedBoxBrush PanelFrame = FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.015f, 0.025f, 0.94f), 12.0f, FLinearColor(0.35f, 0.3f, 0.2f), 2.0f);
	FButtonStyle ButtonStyle;
};
