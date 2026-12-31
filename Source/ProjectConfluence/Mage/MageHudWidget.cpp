#include "MageHudWidget.h"
#include "AbilitySystemComponent.h"
#include "Algo/Find.h"
#include "EngineUtils.h"
#include "Input/DragAndDrop.h"
#include "MageAltar.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageHUD.h"
#include "MageHuntingZone.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MageHud"

/** A piece on its way to another space. It stays where it was until it is dropped */
class FMageItemDrag : public FDragDropOperation
{
public:

	DRAG_DROP_OPERATOR_TYPE(FMageItemDrag, FDragDropOperation)

	FMageItemDrag(EMageStorage InFrom, int32 InIndex, const FMageItem& InItem, const FVector2f& InPosition)
		: From(InFrom), Index(InIndex), Item(InItem), Position(InPosition)
	{
		MouseCursor = EMouseCursor::GrabHandClosed;
	}

	virtual void OnDragged(const FDragDropEvent& Event) override { Position = FVector2f(Event.GetScreenSpacePosition()); }

	const EMageStorage From;
	const int32 Index;
	const FMageItem Item;
	/** Of the cursor, on the whole desktop */
	FVector2f Position;
};

namespace
{
	const FLinearColor PaleGold(0.85f, 0.75f, 0.5f);
	const FLinearColor ManaBlue(0.03f, 0.15f, 0.8f);

	FSlateFontInfo Font(int32 Size, bool bBold = true)
	{
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		Info.OutlineSettings.OutlineSize = 1;
		return Info;
	}

	FText Decimals(float Value)
	{
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = 2;
		return FText::AsNumber(Value, &Options);
	}

	/** A shape of which only a fraction is seen, like a container that fills up */
	class SMageFill : public SLeafWidget
	{
	public:

		SLATE_BEGIN_ARGS(SMageFill) : _Brush(nullptr), _Fraction(1.0f), _Color(FLinearColor::White), _bHorizontal(false) {}
			SLATE_ARGUMENT(const FSlateBrush*, Brush)
			SLATE_ATTRIBUTE(float, Fraction)
			SLATE_ATTRIBUTE(FLinearColor, Color)
			/** From left to right instead of from the bottom up */
			SLATE_ARGUMENT(bool, bHorizontal)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Brush = Args._Brush;
			Fraction = Args._Fraction;
			Color = Args._Color;
			bHorizontal = Args._bHorizontal;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
		{
			const float Shown = FMath::Clamp(Fraction.Get(), 0.0f, 1.0f);
			if (Shown <= 0.0f)
			{
				return Layer;
			}

			const FVector2f Size = Geometry.GetLocalSize();
			const FVector2f Visible = bHorizontal ? FVector2f(Size.X * Shown, Size.Y) : FVector2f(Size.X, Size.Y * Shown);
			const FVector2f Offset = bHorizontal ? FVector2f::ZeroVector : FVector2f(0.0f, Size.Y - Visible.Y);
			Elements.PushClip(FSlateClippingZone(Geometry.MakeChild(Visible, FSlateLayoutTransform(Offset))));
			FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), Brush, ESlateDrawEffect::None,
				Color.Get() * Style.GetColorAndOpacityTint());
			Elements.PopClip();
			return Layer;
		}

	private:

		const FSlateBrush* Brush = nullptr;
		TAttribute<float> Fraction;
		TAttribute<FLinearColor> Color;
		bool bHorizontal = false;
	};

	/** An image as big as it fits, without stretching it */
	class SMageIcon : public SLeafWidget
	{
	public:

		SLATE_BEGIN_ARGS(SMageIcon) : _Image(nullptr), _Color(FLinearColor::White) {}
			SLATE_ATTRIBUTE(const FSlateBrush*, Image)
			SLATE_ATTRIBUTE(FLinearColor, Color)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Image = Args._Image;
			Color = Args._Color;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
		{
			if (const FSlateBrush* Brush = Image.Get())
			{
				const FVector2f Available = Geometry.GetLocalSize();
				const FVector2f Original = Brush->GetImageSize();
				const FVector2f Size = Original * FMath::Min(Available.X / Original.X, Available.Y / Original.Y);
				FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform((Available - Size) * 0.5f)), Brush,
					bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect, Color.Get() * Style.GetColorAndOpacityTint());
			}
			return Layer;
		}

	private:

		TAttribute<const FSlateBrush*> Image;
		TAttribute<FLinearColor> Color;
	};

	/** Something that pieces can be dragged from and dropped on */
	class SMageCell : public SCompoundWidget
	{
	public:

		SLATE_BEGIN_ARGS(SMageCell) : _Highlight(nullptr) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			/** Drawn on top while what is being dragged can be dropped here */
			SLATE_ARGUMENT(const FSlateBrush*, Highlight)
			SLATE_ARGUMENT(TFunction<void(const FPointerEvent&)>, OnPressed)
			/** Null if there is nothing to drag */
			SLATE_ARGUMENT(TFunction<TSharedPtr<FMageItemDrag>(const FPointerEvent&)>, OnDragged)
			SLATE_ARGUMENT(TFunction<bool(const FMageItemDrag&)>, CanDrop)
			SLATE_ARGUMENT(TFunction<void(const FMageItemDrag&)>, OnDropped)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			OnPressed = Args._OnPressed;
			OnDragged = Args._OnDragged;
			CanDrop = Args._CanDrop;
			OnDropped = Args._OnDropped;
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ Args._Content.Widget ]
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(Args._Highlight)
					.Visibility_Lambda([this] { return bDropHere ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
			];
		}

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
		{
			OnPressed(Event);
			// With Ctrl the piece has already left
			const bool bDrag = OnDragged && Event.GetEffectingButton() == EKeys::LeftMouseButton && !Event.IsControlDown();
			return bDrag ? FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton) : FReply::Handled();
		}

		// Otherwise the second click of a fast pair would reach the game
		virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override { return OnMouseButtonDown(Geometry, Event); }

		virtual FReply OnDragDetected(const FGeometry&, const FPointerEvent& Event) override
		{
			const TSharedPtr<FMageItemDrag> Dragged = OnDragged ? OnDragged(Event) : nullptr;
			return Dragged ? FReply::Handled().BeginDragDrop(Dragged.ToSharedRef()) : FReply::Handled();
		}

		virtual void OnDragEnter(const FGeometry&, const FDragDropEvent& Event) override { bDropHere = Accepts(Event); }
		virtual void OnDragLeave(const FDragDropEvent&) override { bDropHere = false; }

		virtual FReply OnDragOver(const FGeometry&, const FDragDropEvent& Event) override
		{
			// What is in the space may have changed meanwhile
			bDropHere = Accepts(Event);
			return bDropHere ? FReply::Handled() : FReply::Unhandled();
		}

		virtual FReply OnDrop(const FGeometry&, const FDragDropEvent& Event) override
		{
			bDropHere = false;
			if (Accepts(Event))
			{
				OnDropped(*Event.GetOperationAs<FMageItemDrag>());
			}
			return FReply::Handled();
		}

	private:

		bool Accepts(const FDragDropEvent& Event) const
		{
			const TSharedPtr<FMageItemDrag> Dragged = Event.GetOperationAs<FMageItemDrag>();
			return Dragged && CanDrop(*Dragged);
		}

		TFunction<void(const FPointerEvent&)> OnPressed;
		TFunction<TSharedPtr<FMageItemDrag>(const FPointerEvent&)> OnDragged;
		TFunction<bool(const FMageItemDrag&)> CanDrop;
		TFunction<void(const FMageItemDrag&)> OnDropped;
		bool bDropHere = false;
	};
}

void SMageHud::Construct(const FArguments& Args, AMageHUD* InHUD)
{
	HUD = InHUD;

	const FLinearColor Edge(0.35f, 0.3f, 0.2f);
	ButtonStyle
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.035f, 0.9f), 8.0f, Edge, 2.0f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.08f, 0.14f, 0.95f), 8.0f, PaleGold, 2.0f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.95f), 8.0f, PaleGold, 2.0f))
		.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.015f, 0.02f, 0.9f), 8.0f, FLinearColor(0.12f, 0.11f, 0.09f), 2.0f))
		.SetNormalPadding(FMargin(0.0f))
		.SetPressedPadding(FMargin(0.0f));

	RarityFrames.Reserve(static_cast<int32>(EMageRarity::Count));
	for (int32 Index = 0; Index < static_cast<int32>(EMageRarity::Count); ++Index)
	{
		const FLinearColor Color = MageItems::GetColor(static_cast<EMageRarity>(Index));
		RarityFrames.Emplace(FLinearColor(Color.R * 0.22f, Color.G * 0.22f, Color.B * 0.22f, 0.95f), 10.0f, Color, 3.0f);
	}

	const auto LoadIcon = [this](const FString& Name, const FVector2f& Size = FVector2f(128.0f, 128.0f))
	{
		Icons.Add(Name, MakeShared<FSlateVectorImageBrush>(FPaths::ProjectContentDir() / TEXT("Mage/Icons") / Name + TEXT(".svg"), Size));
	};
	for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
	{
		const EMageItemSlot Slot = static_cast<EMageItemSlot>(Index);
		LoadIcon(GetItemIcon(Slot), Slot == EMageItemSlot::Staff ? FVector2f(110.0f, 200.0f) : FVector2f(128.0f, 128.0f));
	}
	for (int32 Index = 0; Index < MageFood::KindCount; ++Index)
	{
		LoadIcon(GetFoodIcon(static_cast<EMageFood>(Index)));
	}
	for (int32 Index = 0; Index < MagePets::KindCount; ++Index)
	{
		LoadIcon(GetPetIcon(static_cast<EMagePetKind>(Index)));
	}
	for (int32 Index = 0; Index < MageResources::KindCount; ++Index)
	{
		LoadIcon(MageResources::GetName(static_cast<EMageResource>(Index)));
	}
	for (int32 Index = 0; Index < static_cast<int32>(EMageClass::Count); ++Index)
	{
		LoadIcon(GetElementIcon(static_cast<EMageClass>(Index)));
	}
	LoadIcon(TEXT("Gold"));
	LoadIcon(TEXT("Backdrop"), FVector2f(596.0f, 472.0f));
	LoadIcon(TEXT("FusionBackdrop"), FVector2f(440.0f, 480.0f));
	LoadIcon(TEXT("UpgradeBackdrop"), FVector2f(440.0f, 480.0f));

	// Only the buttons and the panels react to the mouse: through the rest you can still aim and shoot
	SetVisibility(EVisibility::SelfHitTestInvisible);

	ChildSlot
	[
		SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(28.0f, 0.0f, 0.0f, 24.0f)
		[
			SNew(SHorizontalBox)
			.Visibility(EVisibility::HitTestInvisible)
			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeOrb(LOCTEXT("Life", "LIFE"), FLinearColor(0.65f, 0.01f, 0.01f), UMageAttributeSet::GetHealthAttribute(), UMageAttributeSet::GetMaxHealthAttribute()) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(14.0f, 0.0f, 0.0f, 0.0f)
			[ MakeOrb(LOCTEXT("Mana", "MANA"), ManaBlue, UMageAttributeSet::GetManaAttribute(), UMageAttributeSet::GetMaxManaAttribute()) ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom)
		.Padding(TAttribute<FMargin>::CreateLambda([this] { return FMargin(0.0f, 0.0f, GetWindowOverlap() * 2.0f, 20.0f); }))
		[
			SNew(SVerticalBox)
			.Visibility(EVisibility::HitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSlot(EMageAbilitySlot::Basic) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSlot(EMageAbilitySlot::Strong) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSlot(EMageAbilitySlot::Area) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeSlot(EMageAbilitySlot::Ultimate) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(18.0f, 0.0f, 0.0f, 0.0f)[ MakeMealSlot() ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[ MakeExperience() ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 28.0f, 24.0f)
		[
			SNew(SVerticalBox)
			// The inventory takes their place
			.Visibility_Lambda([this] { return IsWindowOpen() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.0f, 0.0f, 0.0f, 14.0f)
			[
				SNew(SOverlay)
				.Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Skills", "Skills"), EMagePanel::Skills, MakeSkills(), SkillsWidth) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Character", "Character"), EMagePanel::Character, MakeCharacter()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Cooking", "Cooking"), EMagePanel::Cooking, MakeCooking()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Smelting", "Smelting"), EMagePanel::Smelting, MakeRefining(EMageTrade::Smelting)) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Woodworking", "Woodworking"), EMagePanel::Woodworking, MakeRefining(EMageTrade::Woodworking)) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Weaving", "Weaving"), EMagePanel::Weaving, MakeRefining(EMageTrade::Weaving)) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Leatherworking", "Leatherworking"), EMagePanel::Leatherworking, MakeRefining(EMageTrade::Leatherworking)) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(SBorder).BorderImage(&SlotFrame).Padding(12.0f, 5.0f).Visibility(EVisibility::HitTestInvisible)
				[ MakeGold() ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SHorizontalBox)
				.Visibility(EVisibility::SelfHitTestInvisible)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(LOCTEXT("InventoryButton", "Inventory"), LOCTEXT("InventoryKey", "I"), EMagePanel::Inventory) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(LOCTEXT("SkillsButton", "Skills"), LOCTEXT("SkillsKey", "K"), EMagePanel::Skills) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(LOCTEXT("CharacterButton", "Character"), LOCTEXT("CharacterKey", "C"), EMagePanel::Character) ]
			]
		]

		+ SOverlay::Slot().HAlign(HAlign_Right)[ MakeWindow() ]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 0.0f, 110.0f)
		[ MakePanel(LOCTEXT("Travel", "Where do you want to hunt?"), EMagePanel::Travel, MakeTravel(), TravelWidth) ]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.0f, 0.0f, 0.0f, 110.0f)
		[ MakePanel(LOCTEXT("Altar", "Altar of the Elements"), EMagePanel::Altar, MakeAltar(), AltarWidth) ]

		// Next to the bag, and above the abilities
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.0f, 0.0f, WindowWidth + PanelGap, 110.0f)
		[
			SNew(SOverlay)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot().VAlign(VAlign_Center)[ MakePanel(LOCTEXT("CraftingStation", "Crafting Station"), EMagePanel::Upgrade, MakeCrafting(), CraftingWidth) ]
			+ SOverlay::Slot().VAlign(VAlign_Center)[ MakePanel(LOCTEXT("Stash", "Stash"), EMagePanel::Stash, MakeStash(), StashWidth) ]
			+ SOverlay::Slot().VAlign(VAlign_Center)[ MakePanel(LOCTEXT("Shop", "Shop"), EMagePanel::Shop, MakeShop()) ]
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
		.Padding(TAttribute<FMargin>::CreateLambda([this] { return FMargin(Details.Position.X, Details.Position.Y, 0.0f, 0.0f); }))
		[ MakeDetails() ]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
		.Padding(TAttribute<FMargin>::CreateLambda([this] { return FMargin(DragPosition.X, DragPosition.Y, 0.0f, 0.0f); }))
		[ MakeDragged() ]
	];
}

TSharedRef<SWidget> SMageHud::MakeOrb(const FText& Label, const FLinearColor& Color, const FGameplayAttribute& Current, const FGameplayAttribute& Max)
{
	return SNew(SBox).WidthOverride(128.0f).HeightOverride(128.0f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(&Ring) ]
		+ SOverlay::Slot().Padding(5.0f)
		[
			SNew(SMageFill).Brush(&Circle).Color(Color)
			.Fraction_Lambda([this, Current, Max] { const float Most = GetAttribute(Max); return Most > 0.0f ? GetAttribute(Current) / Most : 0.0f; })
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.85f)).Text(Label) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Font(Font(16))
				.Text_Lambda([this, Current, Max]
				{
					return FText::Format(INVTEXT("{0} / {1}"), FMath::CeilToInt(GetAttribute(Current)), FMath::RoundToInt(GetAttribute(Max)));
				})
			]
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeSlot(EMageAbilitySlot Slot)
{
	const int32 Index = static_cast<int32>(Slot);
	const FText Keys[] = { INVTEXT("LMB"), INVTEXT("RMB"), INVTEXT("Q"), INVTEXT("E") };

	return SNew(SBox).WidthOverride(116.0f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(76.0f).HeightOverride(76.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
				+ SOverlay::Slot().Padding(4.0f)
				[
					SNew(SMageFill).Brush(&SlotFill)
					.Fraction_Lambda([this, Slot] { float Remaining; return GetReadiness(Slot, Remaining); })
					.Color_Lambda([this, Slot]
					{
						float Remaining;
						const FLinearColor Color = MageClasses::GetInfo(GetBuild().GetSource(Slot)).Color;
						// Dark while it recharges, gray without enough mana
						return GetReadiness(Slot, Remaining) < 1.0f ? FLinearColor(Color.R * 0.25f, Color.G * 0.25f, Color.B * 0.25f)
							: CanPay(Slot) ? Color : FLinearColor(0.06f, 0.06f, 0.08f);
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(22))
					.Text_Lambda([this, Slot]
					{
						float Remaining;
						GetReadiness(Slot, Remaining);
						// The basic one recharges too fast for a number to be read
						return Remaining > 0.0f && Slot != EMageAbilitySlot::Basic ? FText::AsNumber(FMath::CeilToInt(Remaining)) : FText::GetEmpty();
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.0f, 5.0f)
				[ SNew(STextBlock).Font(Font(11)).Text(Keys[Index]) ]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(8.0f, 5.0f)
				[
					SNew(STextBlock).Font(Font(11))
					.ColorAndOpacity_Lambda([this, Slot] { return CanPay(Slot) ? FLinearColor(0.35f, 0.65f, 1.0f) : FLinearColor(1.0f, 0.15f, 0.1f); })
					.Text_Lambda([this, Slot] { return FText::AsNumber(FMath::RoundToInt(GetSlotInfo(Slot).Ability.GetDefaultObject()->GetManaCost())); })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 3.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock).Font(Font(12))
			.Text_Lambda([this, Slot] { return FText::FromString(GetSlotInfo(Slot).Name); })
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeMealSlot()
{
	const auto Readiness = [this] { return GetPlayer() ? 1.0f - GetPlayer()->GetMealCooldown() / MageFood::MealCooldown : 1.0f; };
	return SNew(SBox).WidthOverride(116.0f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(76.0f).HeightOverride(76.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
				+ SOverlay::Slot().Padding(4.0f)
				[
					SNew(SMageFill).Brush(&SlotFill).Fraction_Lambda(Readiness)
					.Color_Lambda([this, Readiness]
					{
						return GetNextDish() == EMageFood::Count ? FLinearColor(0.06f, 0.06f, 0.08f) : MageFood::GetColor() * (Readiness() < 1.0f ? 0.2f : 0.7f);
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(22))
					.Text_Lambda([this]
					{
						const float Remaining = GetPlayer() ? GetPlayer()->GetMealCooldown() : 0.0f;
						return Remaining > 0.0f ? FText::AsNumber(FMath::CeilToInt(Remaining)) : FText::GetEmpty();
					})
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.0f, 5.0f)
				[ SNew(STextBlock).Font(Font(11)).Text(INVTEXT("R")) ]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(8.0f, 5.0f)
				[
					SNew(STextBlock).Font(Font(11))
					.Text_Lambda([this] { return FText::Format(INVTEXT("x{0}"), GetFood(EMageFood::RoastChicken) + GetFood(EMageFood::GrilledMeat)); })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 3.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock).Font(Font(12))
			.Text_Lambda([this] { return GetNextDish() == EMageFood::Count ? LOCTEXT("NoFood", "Food") : FText::FromString(MageFood::GetName(GetNextDish())); })
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeExperience()
{
	return SNew(SBox).HeightOverride(22.0f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(&BarFill).ColorAndOpacity(FLinearColor(0.01f, 0.01f, 0.02f, 0.85f)) ]
		+ SOverlay::Slot().Padding(2.0f)
		[
			SNew(SMageFill).Brush(&BarFill).bHorizontal(true).Color(FLinearColor(0.3f, 0.08f, 0.65f))
			.Fraction_Lambda([this]
			{
				const AMagePlayerState* State = GetState();
				return !State ? 0.0f : IsZoneCompleted() ? 1.0f
					: static_cast<float>(State->GetExperience()) / AMagePlayerState::GetExperienceToNextLevel(State->GetMageLevel());
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font(12))
			.Text_Lambda([this]
			{
				const AMagePlayerState* State = GetState();
				if (!State)
				{
					return FText::GetEmpty();
				}

				const int32 Level = State->GetMageLevel();
				return IsZoneCompleted() ? FText::Format(LOCTEXT("ZoneDone", "Level {0}  -  highest in this zone"), Level)
					: FText::Format(LOCTEXT("Experience", "Level {0}  -  {1} / {2} XP"), Level, State->GetExperience(), AMagePlayerState::GetExperienceToNextLevel(Level));
			})
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeButton(const FText& Label, const FText& Key, EMagePanel Panel)
{
	return SNew(SBox).WidthOverride(92.0f).HeightOverride(64.0f).Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
	[
		// Not focusable, so that the keys keep moving the mage after a click
		SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Panel]
		{
			if (HUD.IsValid())
			{
				HUD->TogglePanel(Panel);
			}
			return FReply::Handled();
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Font(Font(16)).ColorAndOpacity(PaleGold).Text(Key) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Font(Font(11)).Text(Label) ]
		]
	];
}

TSharedRef<SWidget> SMageHud::MakePanel(const FText& Title, EMagePanel Panel, const TSharedRef<SWidget>& Content, float Width)
{
	return SNew(SBox).WidthOverride(Width)
	.Visibility_Lambda([this, Panel] { return HUD.IsValid() && (HUD->GetPanel() == Panel || (Panel == EMagePanel::Upgrade && IsCrafting())) ? EVisibility::Visible : EVisibility::Collapsed; })
	[
		SNew(SBorder).BorderImage(&PanelFrame).Padding(20.0f)
		// Otherwise clicking on the panel would also cast
		.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		.OnMouseDoubleClick_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
			[ SNew(STextBlock).Font(Font(18)).ColorAndOpacity(PaleGold).Text(Title) ]
			+ SVerticalBox::Slot().AutoHeight()[ Content ]
		]
	];
}

bool SMageHud::IsWindowOpen() const
{
	return HUD.IsValid() && HUD->IsWindowOpen();
}

float SMageHud::GetCoveredFraction() const
{
	const float Width = GetTickSpaceGeometry().GetLocalSize().X;
	const float Covered = !IsWindowOpen() ? 0.0f : WindowWidth + (IsCrafting() ? PanelGap + CraftingWidth : IsStashOpen() ? PanelGap + StashWidth : IsShopOpen() ? PanelGap + PanelWidth : 0.0f);
	return Width > 0.0f ? FMath::Min(Covered / Width, 1.0f) : 0.0f;
}

float SMageHud::GetWindowOverlap() const
{
	// Half of the row of abilities, and a small margin
	constexpr float HalfRow = 306.0f;
	const float Width = GetTickSpaceGeometry().GetLocalSize().X;
	return IsWindowOpen() ? FMath::Max(HalfRow + WindowWidth - Width * 0.5f, 0.0f) : 0.0f;
}

TSharedRef<SWidget> SMageHud::MakeWindow()
{
	const auto Shown = [this](bool bBag)
	{
		return TAttribute<EVisibility>::CreateLambda([this, bBag] { return IsWindowOpen() && HUD->IsBagOpen() == bBag ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; });
	};

	return SNew(SBox).WidthOverride(WindowWidth)
	.Visibility_Lambda([this] { return IsWindowOpen() ? EVisibility::Visible : EVisibility::Collapsed; })
	[
		SNew(SBorder).BorderImage(&WindowFrame).Padding(22.0f, 14.0f)
		// Otherwise clicking on the window would also cast
		.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		.OnMouseDoubleClick_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
			[
				SNew(SBox).HeightOverride(54.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)[ MakeTab(LOCTEXT("Inventory", "Inventory"), EMagePanel::Inventory) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(8.0f, 0.0f)[ MakeTab(LOCTEXT("Cosmetics", "Cosmetics"), EMagePanel::Cosmetics) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(54.0f)
						[
							SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
							.OnClicked_Lambda([this]
							{
								if (IsWindowOpen())
								{
									HUD->TogglePanel(HUD->GetPanel());
								}
								return FReply::Handled();
							})
							[ SNew(STextBlock).Font(Font(16)).ColorAndOpacity(PaleGold).Text(INVTEXT("X")) ]
						]
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(true))[ MakeInventory() ] ]
				+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(false))[ MakeCosmetics() ] ]
			]
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeTab(const FText& Label, EMagePanel Panel)
{
	// The inventory is also open while using a station
	const auto IsActive = [this, Panel] { return HUD.IsValid() && (Panel == EMagePanel::Inventory ? HUD->IsBagOpen() : HUD->GetPanel() == Panel); };
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([this, IsActive, Panel]
			{
				// The active one would close the window
				if (HUD.IsValid() && !IsActive())
				{
					HUD->TogglePanel(Panel);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(Font(18)).Text(Label)
				.ColorAndOpacity_Lambda([IsActive] { return IsActive() ? PaleGold : FLinearColor(0.4f, 0.4f, 0.42f); })
			]
		]
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(&ActiveFrame)
			.Visibility_Lambda([IsActive] { return IsActive() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		];
}

TSharedRef<SWidget> SMageHud::MakeInventory()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ MakeEquipment() ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 20.0f, 0.0f, 0.0f)
		[ MakeStorage(LOCTEXT("Bag", "Bag"), EMageStorage::Bag, MageItems::BagSize) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 10.0f, 0.0f, 0.0f)
		[ SNew(SBox).WidthOverride(584.0f)[ MakePetFilter() ] ];
}

TSharedRef<SWidget> SMageHud::MakeStorage(const FText& Label, EMageStorage Storage, int32 Size)
{
	const TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(3.0f));
	for (int32 Index = 0; Index < Size; ++Index)
	{
		Grid->AddSlot(Index % 10, Index / 10)[ SNew(SBox).WidthOverride(53.0f).HeightOverride(53.0f)[ MakeCell(Index, Storage) ] ];
	}

	const TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	auto AddButton = [this, &Buttons](const FText& Text, float Width, TFunction<void()> OnClicked)
	{
		Buttons->AddSlot().AutoWidth().Padding(8.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(Width).HeightOverride(34.0f)
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.OnClicked_Lambda([OnClicked] { OnClicked(); return FReply::Handled(); })
				[ SNew(STextBlock).Font(Font(13)).ColorAndOpacity(PaleGold).Text(Text) ]
			]
		];
	};
	if (Storage == EMageStorage::Stash)
	{
		AddButton(LOCTEXT("StoreAll", "Store all"), 110.0f, [this] { MoveAllItems(true); });
		AddButton(LOCTEXT("TakeAll", "Take all"), 110.0f, [this] { MoveAllItems(false); });
	}
	AddButton(LOCTEXT("Sort", "Sort"), 84.0f, [this, Storage] { SortItems(Storage); });

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(3.0f, 0.0f, 3.0f, 8.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold)
				.Text_Lambda([this, Label, Storage, Size]
				{
					int32 Used = 0;
					for (int32 Index = 0; Index < Size; ++Index)
					{
						Used += GetItem(Index, Storage).IsEmpty() ? 0 : 1;
					}
					return FText::Format(INVTEXT("{0}   {1} / {2}"), Label, Used, Size);
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[ Storage == EMageStorage::Bag ? MakeGold() : SNullWidget::NullWidget ]
			+ SHorizontalBox::Slot().AutoWidth()[ Buttons ]
		]
		+ SVerticalBox::Slot().AutoHeight()[ Grid ];
}

void SMageHud::MoveAllItems(bool bToStash)
{
	if (GetController())
	{
		GetController()->ServerMoveAllItems(bToStash);
	}
}

void SMageHud::SortItems(EMageStorage Storage)
{
	if (!GetController())
	{
		return;
	}

	if (IsCrafting() && Storage == EMageStorage::Bag)
	{
		HUD->FollowSort();
	}
	GetController()->ServerSortItems(Storage);
}

TSharedRef<SWidget> SMageHud::MakeEquipment()
{
	const TSharedRef<SOverlay> Area = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SMageIcon).Image(GetIcon(TEXT("Backdrop"))) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(PaleGold).Text(LOCTEXT("PowerLabel", "POWER")) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[ SNew(STextBlock).Font(Font(26)).Text_Lambda([this] { return FText::AsNumber(GetState() ? GetState()->GetPower() : 0); }) ]
		];
	const auto Place = [&Area](const FBox2f& Where, const TSharedRef<SWidget>& Content)
	{
		Area->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Where.Min.X, Where.Min.Y, 0.0f, 0.0f)
		[ SNew(SBox).WidthOverride(Where.GetSize().X).HeightOverride(Where.GetSize().Y)[ Content ] ];
	};

	// In the order of EMageItemSlot. Around the robe, like on a body
	const FBox2f Places[] = {
		FBox2f(FVector2f(0.0f, 0.0f), FVector2f(124.0f, 236.0f)),
		FBox2f(FVector2f(472.0f, 0.0f), FVector2f(596.0f, 236.0f)),
		FBox2f(FVector2f(240.0f, 0.0f), FVector2f(356.0f, 116.0f)),
		FBox2f(FVector2f(228.0f, 124.0f), FVector2f(368.0f, 304.0f)),
		FBox2f(FVector2f(60.0f, 248.0f), FVector2f(176.0f, 364.0f)),
		FBox2f(FVector2f(420.0f, 248.0f), FVector2f(536.0f, 364.0f)),
		FBox2f(FVector2f(381.0f, 72.0f), FVector2f(459.0f, 150.0f)),
		FBox2f(FVector2f(137.0f, 158.0f), FVector2f(215.0f, 236.0f)),
		FBox2f(FVector2f(381.0f, 158.0f), FVector2f(459.0f, 236.0f)),
	};
	static_assert(UE_ARRAY_COUNT(Places) == MageItems::SlotCount);
	for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
	{
		Place(Places[Index], MakeCell(Index, EMageStorage::Equipment));
	}

	// The dishes in the corner, and what they are made of next to them
	Place(FBox2f(FVector2f(0.0f, 380.0f), FVector2f(92.0f, 472.0f)), MakeFoodCell(EMageFood::RoastChicken));
	Place(FBox2f(FVector2f(98.0f, 380.0f), FVector2f(190.0f, 472.0f)), MakeFoodCell(EMageFood::GrilledMeat));
	Place(FBox2f(FVector2f(206.0f, 408.0f), FVector2f(270.0f, 472.0f)), MakeFoodCell(EMageFood::RawChicken));
	Place(FBox2f(FVector2f(276.0f, 408.0f), FVector2f(340.0f, 472.0f)), MakeFoodCell(EMageFood::RawMeat));

	return SNew(SBox).HeightOverride(472.0f)[ Area ];
}

TSharedRef<SWidget> SMageHud::MakeFoodCell(EMageFood Kind)
{
	const TSharedRef<SWidget> Cell = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
		+ SOverlay::Slot().Padding(8.0f)
		[
			SNew(SMageIcon).Image(GetIcon(GetFoodIcon(Kind)))
			.Color_Lambda([this, Kind] { return GetFood(Kind) > 0 ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.15f); })
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.0f, 4.0f)
		[
			// On the one that would be eaten now
			SNew(STextBlock).Font(Font(12)).ColorAndOpacity(PaleGold)
			.Text_Lambda([this, Kind] { return GetNextDish() == Kind ? INVTEXT("R") : FText::GetEmpty(); })
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(8.0f, 4.0f)
		[ SNew(STextBlock).Font(Font(12)).Text_Lambda([this, Kind] { return FText::AsNumber(GetFood(Kind)); }) ];
	FoodCells.Add({ Cell, Kind });
	return Cell;
}

TSharedRef<SWidget> SMageHud::MakeCosmetics()
{
	const TSharedRef<SUniformGridPanel> Skins = SNew(SUniformGridPanel).SlotPadding(FMargin(4.0f));
	for (int32 Index = 0; Index < MagePets::KindCount; ++Index)
	{
		Skins->AddSlot(Index % 3, Index / 3)[ MakePetSkin(static_cast<EMagePetKind>(Index)) ];
	}

	const auto GetPet = [this] { return GetState() ? GetState()->GetPet() : EMagePetKind::LittleSlime; };
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 8.0f, 0.0f, 12.0f)
		[ SNew(STextBlock).Font(Font(18)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Pet", "Pet")) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(430.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SMageIcon).Image(GetIcon(TEXT("Backdrop"))) ]
				+ SOverlay::Slot().Padding(0.0f, 95.0f, 0.0f, 135.0f)
				[ SNew(SMageIcon).Image_Lambda([this, GetPet] { return GetIcon(GetPetIcon(GetPet())); }) ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom)
				[ SNew(STextBlock).Font(Font(20)).Text_Lambda([GetPet] { return FText::FromString(MagePets::GetName(GetPet())); }) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4.0f, 24.0f, 0.0f, 8.0f)
		[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Skins", "Skins")) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[ Skins ];
}

TSharedRef<SWidget> SMageHud::MakePetSkin(EMagePetKind Kind)
{
	const auto IsOwned = [this, Kind] { return GetState() && GetState()->HasPet(Kind); };
	const auto IsUsed = [this, Kind] { return GetState() && GetState()->GetPet() == Kind; };
	return SNew(SBox).WidthOverride(190.0f).HeightOverride(200.0f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
			.OnClicked_Lambda([this, IsOwned, Kind]
			{
				AMagePlayerController* Player = HUD.IsValid() ? Cast<AMagePlayerController>(HUD->GetOwningPlayerController()) : nullptr;
				if (Player && IsOwned())
				{
					Player->ServerChoosePet(Kind);
				}
				return FReply::Handled();
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.0f).Padding(24.0f, 14.0f, 24.0f, 4.0f)
				[
					SNew(SMageIcon).Image(GetIcon(GetPetIcon(Kind)))
					.Color_Lambda([IsOwned] { return IsOwned() ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.15f); })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ SNew(STextBlock).Font(Font(13)).Text(FText::FromString(MagePets::GetName(Kind))) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 2.0f, 0.0f, 12.0f)
				[
					SNew(STextBlock).Font(Font(11, false))
					.ColorAndOpacity_Lambda([IsUsed] { return IsUsed() ? PaleGold : FLinearColor(0.6f, 0.6f, 0.65f); })
					.Text_Lambda([IsOwned, IsUsed, Kind]
					{
						return IsUsed() ? LOCTEXT("SkinUsed", "In use") : IsOwned() ? LOCTEXT("SkinOwned", "Click to use") : FText::FromString(MagePets::GetSource(Kind));
					})
				]
			]
		]
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(&ActiveFrame)
			.Visibility_Lambda([IsUsed] { return IsUsed() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeDetails()
{
	const auto Line = [this](FText FDetails::* Text, const FSlateFontInfo& LineFont, FLinearColor FDetails::* Color)
	{
		return SNew(STextBlock).Font(LineFont).WrapTextAt(DetailsWidth - 32.0f)
			.Visibility_Lambda([this, Text] { return (Details.*Text).IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			.ColorAndOpacity_Lambda([this, Color] { return Details.*Color; })
			.Text_Lambda([this, Text] { return Details.*Text; });
	};

	return SAssignNew(DetailsCard, SBox).WidthOverride(DetailsWidth)
	.Visibility_Lambda([this] { return Details.Anchor.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
	[
		SNew(SBorder).BorderImage(&DetailsFrame).Padding(3.0f)
		.BorderBackgroundColor_Lambda([this] { return Details.Color; })
		[
			SNew(SBorder).BorderImage(&DetailsFill).Padding(13.0f, 10.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Line(&FDetails::Title, Font(16), &FDetails::Color) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)[ Line(&FDetails::Kind, Font(12, false), &FDetails::Soft) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)[ Line(&FDetails::Value, Font(14), &FDetails::Bright) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)[ Line(&FDetails::Comparison, Font(12, false), &FDetails::ComparisonColor) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)[ Line(&FDetails::Help, Font(11, false), &FDetails::Soft) ]
			]
		]
	];
}

void SMageHud::Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds)
{
	SCompoundWidget::Tick(Geometry, Now, DeltaSeconds);

	UpdateAltar(DeltaSeconds);
	Details = FDetails();
	if (const TSharedPtr<FMageItemDrag> Dragged = Drag.Pin())
	{
		DragPosition = FVector2f(Geometry.AbsoluteToLocal(Dragged->Position)) - FVector2f(DraggedSize * 0.5f);
		return;
	}
	if (!HUD.IsValid() || !HUD->IsBagOpen())
	{
		return;
	}

	for (const FCell& Cell : Cells)
	{
		if (Cell.Widget->IsHovered())
		{
			Details.Anchor = Cell.Widget;
			DescribeItem(Cell.Index, Cell.Storage);
			// An empty space that is not worn has nothing to say
			if (Details.Title.IsEmpty())
			{
				Details.Anchor.Reset();
			}
		}
	}
	for (const FFoodCell& Cell : FoodCells)
	{
		if (Cell.Widget->IsHovered())
		{
			Details.Anchor = Cell.Widget;
			DescribeFood(Cell.Kind);
		}
	}
	if (Details.Anchor.IsValid())
	{
		// To its left, always inside the screen
		const FVector2f Corner = Geometry.AbsoluteToLocal(Details.Anchor->GetTickSpaceGeometry().GetAbsolutePosition());
		const FVector2f Free = Geometry.GetLocalSize() - FVector2f(DetailsCard->GetDesiredSize());
		Details.Position = FVector2f(FMath::Clamp(Corner.X - DetailsWidth - 8.0f, 0.0f, FMath::Max(Free.X, 0.0f)), FMath::Clamp(Corner.Y, 8.0f, FMath::Max(Free.Y - 8.0f, 8.0f)));
	}
}

void SMageHud::DescribeItem(int32 Index, EMageStorage Storage)
{
	const bool bEquipment = Storage == EMageStorage::Equipment;
	const FMageItem Item = GetItem(Index, Storage);
	if (Item.IsEmpty())
	{
		if (bEquipment)
		{
			Details.Title = FText::FromString(MageItems::GetSlotName(static_cast<EMageItemSlot>(Index)));
			Details.Kind = LOCTEXT("NothingWorn", "Nothing worn here");
		}
		return;
	}

	if (Item.IsStack())
	{
		DescribeStack(Item, Storage);
		return;
	}

	Details.Title = FText::FromString(MageItems::GetName(Item));
	Details.Color = MageItems::GetColor(Item.Rarity);
	Details.Kind = FText::Format(LOCTEXT("ItemKind", "Tier {0}     Level {1} of {2}     Power {3}"), Item.Tier, Item.Level, MageItems::MaxLevel, MageItems::GetPower(Item));
	Details.Value = FText::FromString(MageItems::DescribeValue(Item));
	const FText Send = IsCrafting() ? LOCTEXT("FuseClick", "Ctrl + click to place it or take it out")
		: Storage == EMageStorage::Stash ? LOCTEXT("StashClick", "Ctrl + click to take it to the bag")
		: IsStashOpen() ? LOCTEXT("StoreClick", "Ctrl + click to take it to the stash")
		: IsShopOpen() && !bEquipment ? FText::Format(LOCTEXT("SellClick", "Ctrl + click to sell it for {0} gold"), MageItems::GetPrice(Item))
		: bEquipment ? LOCTEXT("WornClick", "Ctrl + click to take it off") : LOCTEXT("BagClick", "Ctrl + click to put it on");
	Details.Help = FText::Format(INVTEXT("{0}\n{1}{2}"), LOCTEXT("DragHelp", "Hold the left click to drag it"), Send,
		Storage == EMageStorage::Bag ? LOCTEXT("DestroyClick", "\nShift + right click to destroy it") : FText::GetEmpty());
	if (!bEquipment)
	{
		const FMageItem Worn = GetItem(static_cast<int32>(Item.Slot), EMageStorage::Equipment);
		const float Difference = Worn.IsEmpty() ? 1.0f : MageItems::GetValue(Item) - MageItems::GetValue(Worn);
		Details.Comparison = Worn.IsEmpty() ? LOCTEXT("NoneWorn", "You wear nothing there")
			: FText::Format(LOCTEXT("NowWorn", "You wear: {0}"), FText::FromString(MageItems::DescribeValue(Worn)));
		Details.ComparisonColor = FMath::IsNearlyZero(Difference) ? Details.Soft
			: Difference > 0.0f ? FLinearColor(0.2f, 0.85f, 0.2f) : FLinearColor(1.0f, 0.2f, 0.12f);
	}
}

void SMageHud::DescribeStack(const FMageItem& Stack, EMageStorage Storage)
{
	Details.Title = FText::FromString(MageItems::GetName(Stack));
	Details.Color = MageResources::GetColor(Stack.Resource);
	Details.Kind = FText::Format(LOCTEXT("StackKind", "Tier {0}     {1} of {2}"), Stack.Tier, Stack.Amount, MageResources::StackSize);
	if (MageResources::IsRaw(Stack.Resource))
	{
		const EMageResource Refined = static_cast<EMageResource>(static_cast<int32>(Stack.Resource) + MageResources::RawCount);
		Details.Value = FText::Format(LOCTEXT("RawValue", "{0} make 1 {1}, with {2}"), MageResources::RawPerTry, FText::FromString(MageResources::GetName(Refined)),
			FText::FromString(MageTrades::GetName(MageResources::GetTrade(Refined))));
	}
	else
	{
		FString Pieces;
		for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
		{
			const EMageItemSlot Slot = static_cast<EMageItemSlot>(Index);
			if (MageItems::GetMaterial(Slot) == Stack.Resource)
			{
				Pieces += (Pieces.IsEmpty() ? TEXT("") : TEXT(", ")) + MageItems::GetSlotName(Slot);
			}
		}
		Details.Value = FText::Format(LOCTEXT("RefinedValue", "Levels up tier {0} pieces: {1}"), Stack.Tier, FText::FromString(Pieces));
	}
	Details.Help = FText::Format(INVTEXT("{0}{1}{2}"), LOCTEXT("StackDragHelp", "Hold the left click to drag it"),
		Storage == EMageStorage::Stash ? LOCTEXT("StackTake", "\nCtrl + click to take it to the bag") : IsStashOpen() ? LOCTEXT("StackStore", "\nCtrl + click to take it to the stash")
			: IsShopOpen() ? FText::Format(LOCTEXT("StackSell", "\nCtrl + click to sell them all for {0} gold"), MageItems::GetPrice(Stack))
			: IsUpgrading() && HUD->IsUpgradeResource(Stack) ? LOCTEXT("StackPlace", "\nCtrl + click to place it or take it out") : FText::GetEmpty(),
		Storage == EMageStorage::Bag ? LOCTEXT("StackDestroy", "\nShift + right click to destroy it") : FText::GetEmpty());
}

void SMageHud::DescribeFood(EMageFood Kind)
{
	Details.Title = FText::FromString(MageFood::GetName(Kind));
	Details.Color = MageFood::GetColor();
	Details.Kind = FText::Format(LOCTEXT("FoodAmount", "You have {0}"), GetFood(Kind));
	if (MageFood::GetIngredient(Kind) != EMageFood::Count)
	{
		const int32 Level = GetState() ? GetState()->GetTrade(EMageTrade::Cooking).Level : 1;
		Details.Value = FText::Format(LOCTEXT("DishValue", "Recovers {0} % of your life in {1} seconds"),
			FMath::RoundToInt(MageFood::GetHealedLife(Level) * 100.0f), FMath::RoundToInt(MageFood::HealingTime));
		Details.Help = GetNextDish() == Kind ? LOCTEXT("DishHelp", "Press R to eat it") : FText::GetEmpty();
		return;
	}
	for (const EMageFood Dish : MageFood::Dishes)
	{
		if (MageFood::GetIngredient(Dish) == Kind)
		{
			Details.Value = FText::Format(LOCTEXT("IngredientValue", "{0} make a {1}"), MageFood::IngredientsPerDish, FText::FromString(MageFood::GetName(Dish)));
			Details.Help = LOCTEXT("IngredientHelp", "At the cooking station in the city");
		}
	}
}

const FSlateBrush* SMageHud::GetIcon(const FString& Name) const
{
	return Icons.FindChecked(Name).Get();
}

FString SMageHud::GetItemIcon(EMageItemSlot Slot)
{
	return MageItems::GetSlotName(Slot).Replace(TEXT(" "), TEXT(""));
}

FString SMageHud::GetIconName(const FMageItem& Item)
{
	return Item.IsStack() ? MageResources::GetName(Item.Resource) : GetItemIcon(Item.Slot);
}

FString SMageHud::GetFoodIcon(EMageFood Kind)
{
	return MageFood::GetName(Kind).Replace(TEXT(" "), TEXT(""));
}

FString SMageHud::GetElementIcon(EMageClass Class)
{
	return TEXT("Element") + MageClasses::GetInfo(Class).Name;
}

FString SMageHud::GetPetIcon(EMagePetKind Kind)
{
	return MagePets::GetName(Kind).Replace(TEXT("Mini "), TEXT("")).Replace(TEXT(" "), TEXT(""));
}

TSharedRef<SWidget> SMageHud::MakeStash()
{
	return MakeStorage(LOCTEXT("Stored", "Stored"), EMageStorage::Stash, MageItems::StashSize);
}

TSharedRef<SWidget> SMageHud::MakeGold()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
		[ SNew(SBox).WidthOverride(22.0f).HeightOverride(22.0f)[ SNew(SMageIcon).Image(GetIcon(TEXT("Gold"))) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text_Lambda([this] { return FText::AsNumber(GetState() ? GetState()->GetGold() : 0); }) ];
}

TSharedRef<SWidget> SMageHud::MakePetFilter()
{
	const auto GetFilter = [this] { return GetState() ? GetState()->GetPetFilter() : EMageRarity::Common; };
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
		[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(LOCTEXT("PetFilter", "Pet picks up")) ];
	for (int32 Index = 0; Index < static_cast<int32>(EMageRarity::Count); ++Index)
	{
		const EMageRarity Rarity = static_cast<EMageRarity>(Index);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(34.0f).HeightOverride(34.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).ContentPadding(FMargin(9.0f)).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
					.OnClicked_Lambda([this, Rarity]
					{
						if (GetController())
						{
							GetController()->ServerSetPetFilter(Rarity);
						}
						return FReply::Handled();
					})
					[
						// The ones it leaves on the ground are dimmed
						SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.ColorAndOpacity_Lambda([GetFilter, Rarity] { return MageItems::GetColor(Rarity).CopyWithNewOpacity(Rarity >= GetFilter() ? 1.0f : 0.15f); })
					]
				]
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(&ActiveFrame)
					.Visibility_Lambda([GetFilter, Rarity] { return GetFilter() == Rarity ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
			]
		];
	}
	Row->AddSlot().FillWidth(1.0f).HAlign(HAlign_Right).VAlign(VAlign_Center)
	[
		SNew(STextBlock).Font(Font(13)).ColorAndOpacity_Lambda([GetFilter] { return MageItems::GetColor(GetFilter()); })
		.Text_Lambda([GetFilter]
		{
			const EMageRarity Filter = GetFilter();
			const FText Name = FText::FromString(MageItems::GetName(Filter));
			return Filter == EMageRarity::Common ? LOCTEXT("PetFilterAll", "Everything")
				: Filter == EMageRarity::Legendary ? FText::Format(LOCTEXT("PetFilterBest", "Only {0}"), Name)
				: FText::Format(LOCTEXT("PetFilterBetter", "{0} or better"), Name);
		})
	];
	return Row;
}

TSharedRef<SWidget> SMageHud::MakeShop()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("ShopBuy", "Buy")) ];
	for (const EMageFood Dish : MageFood::Dishes)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(56.0f).HeightOverride(56.0f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
					+ SOverlay::Slot().Padding(6.0f)[ SNew(SMageIcon).Image(GetIcon(GetFoodIcon(Dish))) ]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(12.0f, 0.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).Font(Font(13)).Text(FText::FromString(MageFood::GetName(Dish))) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
					.Text_Lambda([this, Dish] { return FText::Format(LOCTEXT("ShopCarried", "You have {0}"), GetFood(Dish)); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(100.0f).HeightOverride(44.0f)
				[
					SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.IsEnabled_Lambda([this, Dish] { return GetState() && GetState()->CanBuy(Dish); })
					.OnClicked_Lambda([this, Dish]
					{
						if (GetController())
						{
							GetController()->ServerBuy(Dish);
						}
						return FReply::Handled();
					})
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
						[ SNew(SBox).WidthOverride(20.0f).HeightOverride(20.0f)[ SNew(SMageIcon).Image(GetIcon(TEXT("Gold"))) ] ]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(FText::AsNumber(MageFood::DishPrice)) ]
					]
				]
			]
		];
	}

	List->AddSlot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 10.0f)
	[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("ShopSell", "Sell")) ];
	List->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(120.0f)
		[
			SNew(SMageCell).Highlight(&HighlightFrame)
			.OnPressed([](const FPointerEvent&) {})
			// What is worn has to be taken off first, so that it is never sold by mistake
			.CanDrop([](const FMageItemDrag& Dragged) { return Dragged.From == EMageStorage::Bag; })
			.OnDropped([this](const FMageItemDrag& Dragged) { SellItem(Dragged.Index, Dragged.Item); })
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(12, false)).Justification(ETextJustify::Center)
					.Text_Lambda([this]
					{
						const TSharedPtr<FMageItemDrag> Dragged = Drag.Pin();
						return Dragged && Dragged->From == EMageStorage::Bag
							? FText::Format(LOCTEXT("SellDrop", "Drop it here to sell it\nfor {0} gold"), MageItems::GetPrice(Dragged->Item))
							: LOCTEXT("SellHelp", "Drag pieces or resources here from the bag,\nor press Ctrl + click on them.\nThey cannot be bought back");
					})
				]
			]
		]
	];
	return List;
}

void SMageHud::SellItem(int32 BagIndex, const FMageItem& Item)
{
	if (GetController())
	{
		GetController()->ServerSell(BagIndex, Item);
	}
}

TSharedRef<SWidget> SMageHud::MakeFusionSlot(int32 Place)
{
	const bool bMain = Place == INDEX_NONE;
	const auto GetShown = [this, bMain, Place] { return bMain ? GetMainItem() : GetMaterial(Place); };
	return SNew(SMageCell).Highlight(&HighlightFrame)
		.OnPressed([this, bMain, Place](const FPointerEvent& Event)
		{
			if (!HUD.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return;
			}
			if (bMain)
			{
				HUD->ChoosePiece(INDEX_NONE, false);
			}
			else
			{
				HUD->SetMaterial(Place, INDEX_NONE);
			}
		})
		.CanDrop([this, bMain](const FMageItemDrag& Dragged)
		{
			// The first piece is always the main one, wherever it is dropped
			return bMain || GetMainItem().IsEmpty() ? Dragged.From != EMageStorage::Stash && Dragged.Item.IsPiece()
				: Dragged.From == EMageStorage::Bag && GetState()->IsFusionMaterial(HUD->GetMainIndex(), HUD->IsMainWorn(), Dragged.Index);
		})
		.OnDropped([this, bMain, Place](const FMageItemDrag& Dragged)
		{
			if (!HUD.IsValid())
			{
				return;
			}
			if (bMain || GetMainItem().IsEmpty())
			{
				HUD->ChoosePiece(Dragged.Index, Dragged.From == EMageStorage::Equipment);
			}
			else
			{
				HUD->SetMaterial(Place, Dragged.Index);
			}
		})
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ MakeItemLook(GetShown) ]
			+ SOverlay::Slot().Padding(14.0f)
			[
				// What goes in each empty place, once it is known
				SNew(SMageIcon).Color(FLinearColor(1.0f, 1.0f, 1.0f, 0.12f))
				.Image_Lambda([this, GetShown]() -> const FSlateBrush*
				{
					const FMageItem Main = GetMainItem();
					return GetShown().IsEmpty() && MageItems::CanBeFused(Main) ? GetIcon(GetItemIcon(Main.Slot)) : nullptr;
				})
			]
		];
}

TSharedRef<SWidget> SMageHud::MakeFusion()
{
	const TSharedRef<SOverlay> Area = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SMageIcon).Image(GetIcon(TEXT("FusionBackdrop"))) ];
	const auto Place = [&Area](const FBox2f& Where, const TSharedRef<SWidget>& Content)
	{
		Area->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Where.Min.X, Where.Min.Y, 0.0f, 0.0f)
		[ SNew(SBox).WidthOverride(Where.GetSize().X).HeightOverride(Where.GetSize().Y)[ Content ] ];
	};

	// From each material to the main piece. They light up when it is placed. FusionBackdrop.svg has their grooves
	const auto Channel = [this, &Place](const FBox2f& Where, int32 Material)
	{
		Place(Where, SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.ColorAndOpacity_Lambda([this, Material] { return GetMaterial(Material).IsEmpty() ? FLinearColor(0.05f, 0.045f, 0.03f) : FLinearColor(1.0f, 0.6f, 0.12f); }));
	};
	Channel(FBox2f(FVector2f(72.0f, 107.0f), FVector2f(78.0f, 290.0f)), 0);
	Channel(FBox2f(FVector2f(78.0f, 107.0f), FVector2f(155.0f, 113.0f)), 0);
	Channel(FBox2f(FVector2f(217.0f, 220.0f), FVector2f(223.0f, 290.0f)), 1);
	Channel(FBox2f(FVector2f(362.0f, 107.0f), FVector2f(368.0f, 290.0f)), 2);
	Channel(FBox2f(FVector2f(285.0f, 107.0f), FVector2f(362.0f, 113.0f)), 2);

	Place(FBox2f(FVector2f(155.0f, 10.0f), FVector2f(285.0f, 220.0f)), MakeFusionSlot());
	for (int32 Index = 0; Index < MageItems::FusionMaterials; ++Index)
	{
		const float X = 10.0f + 145.0f * Index;
		Place(FBox2f(FVector2f(X, 290.0f), FVector2f(X + 130.0f, 470.0f)), MakeFusionSlot(Index));
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this] { return FText::Format(LOCTEXT("CraftingLevel", "Crafting level: {0}"), GetState() ? GetState()->GetTrade(EMageTrade::Crafting).Level : 1); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ SNew(SBox).WidthOverride(440.0f).HeightOverride(480.0f)[ Area ] ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 10.0f)
		[
			SNew(SBox).HeightOverride(66.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(STextBlock).Font(Font(12, false)).Justification(ETextJustify::Center).Text_Lambda([this] { return DescribeFusion(); }) ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(300.0f).HeightOverride(54.0f)
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.IsEnabled_Lambda([this] { return CanFuse(); })
				.OnClicked_Lambda([this] { Fuse(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(Font(18)).ColorAndOpacity(PaleGold)
					.Text_Lambda([this]
					{
						return MageItems::CanBeFused(GetMainItem()) ? FText::Format(LOCTEXT("FuseChance", "Fuse  -  {0} %"), FMath::RoundToInt(GetFusionChance() * 100.0f))
							: LOCTEXT("Fuse", "Fuse");
					})
				]
			]
		];
}

TSharedRef<SWidget> SMageHud::MakeCrafting()
{
	// Hidden instead of collapsed, so that the window keeps its size when changing tabs
	const auto Shown = [this](EMagePanel Panel)
	{
		return TAttribute<EVisibility>::CreateLambda([this, Panel] { return HUD.IsValid() && HUD->GetPanel() == Panel ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; });
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
		[
			SNew(SBox).HeightOverride(46.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 4.0f, 0.0f)[ MakeTab(LOCTEXT("UpgradeTab", "Upgrade"), EMagePanel::Upgrade) ]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(4.0f, 0.0f, 0.0f, 0.0f)[ MakeTab(LOCTEXT("FusionTab", "Fusion"), EMagePanel::Fusion) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(EMagePanel::Upgrade))[ MakeUpgrade() ] ]
			+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(EMagePanel::Fusion))[ MakeFusion() ] ]
		];
}

TSharedRef<SWidget> SMageHud::MakeUpgradeSlot(bool bResource)
{
	const auto GetShown = [this, bResource] { return bResource ? GetPlacedResource() : GetMainItem(); };
	return SNew(SMageCell).Highlight(&HighlightFrame)
		.OnPressed([this, bResource](const FPointerEvent& Event)
		{
			if (!HUD.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return;
			}
			if (bResource)
			{
				HUD->SetResourcePlaced(false);
			}
			else
			{
				HUD->ChoosePiece(INDEX_NONE, false);
			}
		})
		// Each one goes to its place, wherever it is dropped
		.CanDrop([this](const FMageItemDrag& Dragged)
		{
			return HUD.IsValid() && Dragged.From != EMageStorage::Stash && (Dragged.Item.IsPiece() || HUD->IsUpgradeResource(Dragged.Item));
		})
		.OnDropped([this](const FMageItemDrag& Dragged)
		{
			if (!HUD.IsValid())
			{
				return;
			}
			if (Dragged.Item.IsPiece())
			{
				HUD->ChoosePiece(Dragged.Index, Dragged.From == EMageStorage::Equipment);
			}
			else
			{
				HUD->SetResourcePlaced(true);
			}
		})
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ MakeItemLook(GetShown) ]
			+ SOverlay::Slot().Padding(14.0f)
			[
				// Which resource goes there, once it is known
				SNew(SMageIcon).Color(FLinearColor(1.0f, 1.0f, 1.0f, 0.2f))
				.Image_Lambda([this, bResource, GetShown]() -> const FSlateBrush*
				{
					const FMageItem Main = GetMainItem();
					return bResource && GetShown().IsEmpty() && MageItems::CanLevelUp(Main) ? GetIcon(MageResources::GetName(MageItems::GetMaterial(Main.Slot))) : nullptr;
				})
			]
		];
}

TSharedRef<SWidget> SMageHud::MakeUpgrade()
{
	const TSharedRef<SOverlay> Area = SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SMageIcon).Image(GetIcon(TEXT("UpgradeBackdrop"))) ];
	const auto Place = [&Area](const FBox2f& Where, const TSharedRef<SWidget>& Content)
	{
		Area->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Where.Min.X, Where.Min.Y, 0.0f, 0.0f)
		[ SNew(SBox).WidthOverride(Where.GetSize().X).HeightOverride(Where.GetSize().Y)[ Content ] ];
	};

	// From the piece and the resource to the result. They light up when there is enough. UpgradeBackdrop.svg has their grooves
	const auto Channel = [this, &Place](const FBox2f& Where)
	{
		Place(Where, SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.ColorAndOpacity_Lambda([this] { return CanUpgrade() ? FLinearColor(1.0f, 0.6f, 0.12f) : FLinearColor(0.05f, 0.045f, 0.03f); }));
	};
	Channel(FBox2f(FVector2f(160.0f, 142.0f), FVector2f(280.0f, 148.0f)));
	Channel(FBox2f(FVector2f(217.0f, 148.0f), FVector2f(223.0f, 290.0f)));

	Place(FBox2f(FVector2f(30.0f, 40.0f), FVector2f(160.0f, 250.0f)), MakeUpgradeSlot(false));
	Place(FBox2f(FVector2f(155.0f, 290.0f), FVector2f(285.0f, 440.0f)), MakeUpgradeSlot(true));
	// How it will be, dimmed until it can be done
	Place(FBox2f(FVector2f(280.0f, 40.0f), FVector2f(410.0f, 250.0f)),
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.0f)
		.ColorAndOpacity_Lambda([this] { return CanUpgrade() ? FLinearColor::White : FLinearColor(1.0f, 1.0f, 1.0f, 0.35f); })
		[ MakeItemLook([this] { return MageItems::CanLevelUp(GetMainItem()) ? MageItems::GetLeveledUp(GetMainItem()) : FMageItem(); }) ]);

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[ SNew(STextBlock).Font(Font(13)).Text(LOCTEXT("UpgradeAlways", "It always works")) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ SNew(SBox).WidthOverride(440.0f).HeightOverride(480.0f)[ Area ] ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 10.0f)
		[
			SNew(SBox).HeightOverride(66.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(STextBlock).Font(Font(12, false)).Justification(ETextJustify::Center).Text_Lambda([this] { return DescribeUpgrade(); }) ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(300.0f).HeightOverride(54.0f)
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.IsEnabled_Lambda([this] { return CanUpgrade(); })
				.OnClicked_Lambda([this]
				{
					if (GetController() && CanUpgrade())
					{
						GetController()->ServerLevelUp(HUD->GetMainIndex(), HUD->IsMainWorn(), GetMainItem());
					}
					return FReply::Handled();
				})
				[ SNew(STextBlock).Font(Font(18)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Upgrade", "Upgrade")) ]
			]
		];
}

FMageItem SMageHud::GetPlacedResource() const
{
	const FMageItem Main = GetMainItem();
	if (!HUD.IsValid() || !HUD->IsResourcePlaced() || !MageItems::CanLevelUp(Main))
	{
		return FMageItem();
	}
	const EMageResource Material = MageItems::GetMaterial(Main.Slot);
	const int32 Carried = CountResource(Material, Main.Tier);
	return Carried > 0 ? FMageItem::MakeStack(Material, Main.Tier, Carried) : FMageItem();
}

bool SMageHud::CanUpgrade() const
{
	return !GetPlacedResource().IsEmpty() && GetState()->CanLevelUpItem(HUD->GetMainIndex(), HUD->IsMainWorn());
}

FText SMageHud::DescribeUpgrade() const
{
	const FMageItem Main = GetMainItem();
	if (Main.IsEmpty())
	{
		return LOCTEXT("UpgradeHelp", "Place first the piece you want to upgrade:\ndrag it here or press Ctrl + click on it");
	}
	if (!MageItems::CanLevelUp(Main))
	{
		return FText::FromString(MageItems::GetName(Main) + TEXT("\nIt already has the highest level of its tier"));
	}

	const EMageResource Material = MageItems::GetMaterial(Main.Slot);
	const FString Name = MageItems::GetName(FMageItem::MakeStack(Material, Main.Tier, 1));
	const int32 Cost = MageItems::GetLevelUpCost(Main.Level);
	const int32 Carried = CountResource(Material, Main.Tier);
	const FString Next = Carried < Cost ? FString::Printf(TEXT("It takes %d %s, and you carry %d"), Cost, *Name, Carried)
		: GetPlacedResource().IsEmpty() ? FString::Printf(TEXT("Now place %s: it takes %d"), *Name, Cost)
		: FString::Printf(TEXT("It takes %d of your %d %s"), Cost, Carried, *Name);
	const FMageItem Better = MageItems::GetLeveledUp(Main);
	return FText::FromString(FString::Printf(TEXT("%s:  level %d  >  %d\n%s  >  %s\n%s"),
		*MageItems::GetName(Main), Main.Level, Better.Level, *MageItems::DescribeValue(Main), *MageItems::DescribeValue(Better), *Next));
}

TSharedRef<SWidget> SMageHud::MakeResource(EMageResource Resource, int32 Tier)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(76.0f).HeightOverride(76.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
				+ SOverlay::Slot().Padding(8.0f)[ SNew(SMageIcon).Image(GetIcon(MageResources::GetName(Resource))) ]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(8.0f, 4.0f)
				[ SNew(STextBlock).Font(Font(13)).Text_Lambda([this, Resource, Tier] { return FText::AsNumber(CountResource(Resource, Tier)); }) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 4.0f, 0.0f, 0.0f)
		[ SNew(STextBlock).Font(Font(12)).Text(FText::FromString(MageItems::GetName(FMageItem::MakeStack(Resource, Tier, 1)))) ];
}

TSharedRef<SWidget> SMageHud::MakeRecipe(EMageTrade Refining, int32 Tier)
{
	const EMageResource Raw = MageResources::GetRaw(Refining);
	const EMageResource Refined = MageResources::GetRefined(Refining);
	const auto MakeRefineButton = [this, Refining, Tier](const FText& Label, bool bAll)
	{
		return SNew(SBox).HeightOverride(44.0f)
		[
			SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.IsEnabled_Lambda([this, Refining, Tier] { return GetState() && GetState()->CanRefine(Refining, Tier); })
			.OnClicked_Lambda([this, Refining, Tier, bAll]
			{
				if (GetController())
				{
					GetController()->ServerRefine(Refining, Tier, bAll);
				}
				return FReply::Handled();
			})
			[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(Label) ]
		];
	};

	return SNew(SVerticalBox)
		// The first tier always, and the others when there is something of them
		.Visibility_Lambda([this, Raw, Refined, Tier]
		{
			return Tier == 1 || CountResource(Raw, Tier) + CountResource(Refined, Tier) > 0 ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
		})
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ MakeResource(Raw, Tier) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Justification(ETextJustify::Center)
				.Text(FText::Format(LOCTEXT("Recipe", "{0}  >  1"), MageResources::RawPerTry))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ MakeResource(Refined, Tier) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 14.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 5.0f, 0.0f)[ MakeRefineButton(LOCTEXT("RefineOne", "Refine"), false) ]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(5.0f, 0.0f, 0.0f, 0.0f)[ MakeRefineButton(LOCTEXT("RefineAll", "Refine all"), true) ]
		];
}

TSharedRef<SWidget> SMageHud::MakeRefining(EMageTrade Refining)
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this, Refining]
			{
				const int32 Level = GetTrade(Refining).Level;
				return FText::Format(LOCTEXT("RefiningLevel", "Level {0}     Success {1} %"), Level, FMath::RoundToInt(MageResources::GetRefiningChance(Level) * 100.0f));
			})
		];
	for (int32 Tier = 1; Tier <= MageItems::MaxTier; ++Tier)
	{
		List->AddSlot().AutoHeight()[ MakeRecipe(Refining, Tier) ];
	}
	List->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
		.Text(LOCTEXT("RefiningHelp", "It uses what is in your bag.\nIf it fails, the raw resources are lost,\nbut you learn the same"))
	];
	return List;
}

void SMageHud::Fuse()
{
	AMagePlayerController* Player = GetController();
	if (!Player || !CanFuse())
	{
		return;
	}

	TArray<FMageItem> Spent;
	for (int32 Place = 0; Place < MageItems::FusionMaterials; ++Place)
	{
		Spent.Add(GetMaterial(Place));
	}
	Player->ServerFuse(HUD->GetMainIndex(), HUD->IsMainWorn(), GetMainItem(), HUD->GetMaterials(), Spent);
	// They are spent whether it works or not, and what is found later in their spaces was not placed by the player
	HUD->ClearMaterials();
}

const AMageHuntingZone* SMageHud::FindZone(int32 Tier) const
{
	const AMageCharacter* Player = GetPlayer();
	return Player ? AMageHuntingZone::Find(Player->GetWorld(), Tier) : nullptr;
}

TSharedRef<SWidget> SMageHud::MakeTravel()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Tier = 1; Tier <= MageItems::MaxTier; ++Tier)
	{
		List->AddSlot().AutoHeight()[ MakeZone(Tier) ];
	}
	List->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
	[
		SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
		.Text(LOCTEXT("TravelHelp", "To go to the next zone you need its level, and all your equipment\nlegendary, of the tier before. Pieces of the new tier also count"))
	];
	return List;
}

TSharedRef<SWidget> SMageHud::MakeZone(int32 Tier)
{
	const auto IsOpen = [this, Tier] { return GetState() && GetState()->CanEnter(FindZone(Tier)); };
	return SNew(SBox).Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
	// Only those that exist
	.Visibility_Lambda([this, Tier] { return FindZone(Tier) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Font(15))
				.ColorAndOpacity_Lambda([IsOpen] { return IsOpen() ? FLinearColor::White : FLinearColor(0.5f, 0.5f, 0.52f); })
				.Text_Lambda([this, Tier]
				{
					const AMageHuntingZone* Zone = FindZone(Tier);
					return !Zone ? FText::GetEmpty() : FText::FromString(FString::Printf(TEXT("%d. %s   (%s, T%d)"), Tier, *Zone->GetZoneName(), *Zone->GetLevels(), Tier));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.6f, 0.6f, 0.65f))
				.Text_Lambda([this, Tier] { const AMageHuntingZone* Zone = FindZone(Tier); return FText::FromString(Zone ? Zone->GetInhabitants() : FString()); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(1.0f, 0.5f, 0.3f))
				.Visibility_Lambda([IsOpen] { return IsOpen() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				.Text_Lambda([this, Tier]
				{
					const AMageHuntingZone* Zone = FindZone(Tier);
					const AMagePlayerState* State = GetState();
					if (!Zone || !State)
					{
						return FText::GetEmpty();
					}
					const FString Level = State->GetMageLevel() < Zone->GetRequiredLevel()
						? FString::Printf(TEXT("Level %d needed (you are %d)     "), Zone->GetRequiredLevel(), State->GetMageLevel()) : FString();
					const int32 Pieces = State->CountPiecesFor(Tier);
					return FText::FromString(Level + (Pieces < MageItems::SlotCount
						? FString::Printf(TEXT("Legendary T%d pieces worn: %d of %d"), Tier - 1, Pieces, MageItems::SlotCount) : FString()));
				})
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(100.0f).HeightOverride(48.0f)
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.IsEnabled_Lambda(IsOpen)
				.OnClicked_Lambda([this, Tier]
				{
					if (GetController())
					{
						GetController()->ServerTravelTo(const_cast<AMageHuntingZone*>(FindZone(Tier)));
						HUD->ClosePanel();
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(Font(14)).Text_Lambda([IsOpen] { return IsOpen() ? LOCTEXT("Go", "Travel") : LOCTEXT("Closed", "Locked"); })
					.ColorAndOpacity_Lambda([IsOpen] { return IsOpen() ? PaleGold : FLinearColor(0.4f, 0.4f, 0.42f); })
				]
			]
		]
	];
}

namespace
{
	/** The altar is drawn as a triangle: its corners are the elements, its sides the pairs and its center the triple */
	constexpr int32 AltarCenter = 6;
	constexpr int32 AltarNodeCount = 7;
	const FVector2f AltarPlaces[AltarNodeCount] = { { 330.0f, 40.0f }, { 90.0f, 296.0f }, { 570.0f, 296.0f }, { 210.0f, 168.0f }, { 450.0f, 168.0f }, { 330.0f, 296.0f }, { 330.0f, 168.0f } };
	/** The corners of each side */
	const FIntPoint AltarSides[] = { { 0, 1 }, { 0, 2 }, { 1, 2 } };
	constexpr float AltarNodeSize = 68.0f;
	/** Seconds that the button has to be held to add an element */
	constexpr float AltarHold = 1.0f;

	/** A line between two points of its area. It lights up from the first one */
	class SMageLink : public SLeafWidget
	{
	public:

		SLATE_BEGIN_ARGS(SMageLink) : _Color(FLinearColor::White), _Fraction(0.0f) {}
			SLATE_ARGUMENT(FVector2f, From)
			SLATE_ARGUMENT(FVector2f, To)
			SLATE_ATTRIBUTE(FLinearColor, Color)
			SLATE_ATTRIBUTE(float, Fraction)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			From = Args._From;
			To = Args._To;
			Color = Args._Color;
			Fraction = Args._Fraction;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
			FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override
		{
			const auto Draw = [&](int32 At, const FVector2f& End, const FLinearColor& Shown)
			{
				FSlateDrawElement::MakeLines(Elements, At, Geometry.ToPaintGeometry(), TArray<FVector2f>{ From, End }, ESlateDrawEffect::None, Shown, true, 6.0f);
			};
			Draw(Layer, To, FLinearColor(0.05f, 0.045f, 0.03f));
			if (const float Lit = FMath::Clamp(Fraction.Get(), 0.0f, 1.0f); Lit > 0.0f)
			{
				Draw(Layer + 1, FMath::Lerp(From, To, Lit), Color.Get());
			}
			return Layer + 1;
		}

	private:

		FVector2f From = FVector2f::ZeroVector;
		FVector2f To = FVector2f::ZeroVector;
		TAttribute<FLinearColor> Color;
		TAttribute<float> Fraction;
	};
}

FMageBuild SMageHud::GetShownBuild() const
{
	FMageBuild Build = GetBuild();
	if (IsAddingElement() && NewElement != EMageClass::Count)
	{
		// Without the pair of the third one while it is not chosen
		Build.Elements.Add(NewElement);
		Build.Joined = NewJoined;
	}
	else if (Build.Elements.IsValidIndex(ChangingCorner))
	{
		Build.Change(Build.Elements[ChangingCorner], NewElement);
	}
	return Build;
}

SMageHud::FAltarNode SMageHud::GetAltarNode(int32 Index) const
{
	const FMageBuild Build = GetShownBuild();
	const int32 Owned = GetBuild().Elements.Num();
	const auto GetColor = [&Build](int32 Corner) { return MageClasses::GetInfo(Build.Elements[Corner]).Color; };
	FAltarNode Node;
	if (Index < FMageBuild::MaxElements)
	{
		if (Build.Elements.IsValidIndex(Index))
		{
			Node.Class = Build.Elements[Index];
			Node.Name = MageClasses::GetInfo(Node.Class).Name;
			Node.Color = GetColor(Index);
			Node.State = Index < Owned ? EAltarNode::Owned : EAltarNode::New;
		}
		else
		{
			Node.State = CanAddElement(Index) ? EAltarNode::Free : EAltarNode::NeedsLevel;
		}
	}
	else if (Index < AltarCenter)
	{
		const FIntPoint Side = AltarSides[Index - FMageBuild::MaxElements];
		const FMagePair* Pair = Build.Elements.IsValidIndex(Side.Y) ? MageClasses::FindPair(Build.Elements[Side.X], Build.Elements[Side.Y]) : nullptr;
		if (Pair)
		{
			const bool bNew = Side.Y >= Owned;
			Node.Class = Pair->Result;
			Node.Name = Pair->Name;
			Node.Color = Node.Class != EMageClass::Count ? MageClasses::GetInfo(Node.Class).Color : FMath::Lerp(GetColor(Side.X), GetColor(Side.Y), 0.5f);
			Node.State = Side.Y < 2 || Build.Joined == Build.Elements[Side.X] ? (bNew ? EAltarNode::New : EAltarNode::Owned)
				: bNew ? EAltarNode::Choice : EAltarNode::Closed;
		}
	}
	else if (const FMageTriple* Triple = Build.GetTriple())
	{
		Node.Class = Triple->Result;
		Node.Name = Triple->Name;
		Node.Color = Node.Class != EMageClass::Count ? MageClasses::GetInfo(Node.Class).Color : (GetColor(0) + GetColor(1) + GetColor(2)) / 3.0f;
		Node.State = Owned < FMageBuild::MaxElements ? EAltarNode::New : EAltarNode::Owned;
	}
	return Node;
}

const AMageAltar& SMageHud::GetAltar() const
{
	const AMageAltar* Altar = GetPlayer() ? AMageAltar::FindNear(GetPlayer()) : nullptr;
	return Altar ? *Altar : *GetDefault<AMageAltar>();
}

int32 SMageHud::GetElementLevel(int32 Elements) const
{
	return GetAltar().GetRequiredLevel(Elements);
}

int32 SMageHud::GetChangePrice() const
{
	return GetAltar().GetChangePrice(GetState() ? GetState()->GetMageLevel() : 1);
}

bool SMageHud::CanConfirmElement() const
{
	const FMageBuild Build = GetBuild();
	if (IsAddingElement())
	{
		return Build.CanAdd(NewElement, NewJoined);
	}
	return Build.Elements.IsValidIndex(ChangingCorner) && Build.CanChange(Build.Elements[ChangingCorner], NewElement)
		&& GetState() && GetState()->GetGold() >= GetChangePrice();
}

void SMageHud::ConfirmElement()
{
	AMageCharacter* Player = const_cast<AMageCharacter*>(GetPlayer());
	if (IsAddingElement())
	{
		// It goes on until the server adds it
		Player->ServerAddElement(NewElement, NewJoined);
	}
	else
	{
		Player->ServerChangeElement(GetBuild().Elements[ChangingCorner], NewElement);
		StopChoosingElement();
	}
}

bool SMageHud::CanAddElement(int32 Corner) const
{
	return GetState() && Corner == GetBuild().Elements.Num() && GetState()->GetMageLevel() >= GetElementLevel(Corner);
}

void SMageHud::StopChoosingElement()
{
	AddingCorner = INDEX_NONE;
	ChangingCorner = INDEX_NONE;
	NewElement = EMageClass::Count;
	NewJoined = EMageClass::Count;
	HoldTime = 0.0f;
}

void SMageHud::UpdateAltar(float DeltaSeconds)
{
	const FMageBuild Build = GetBuild();
	// Also when the server has just added it
	if (IsChoosingElement() && (!HUD.IsValid() || HUD->GetPanel() != EMagePanel::Altar
		|| (IsAddingElement() ? AddingCorner != Build.Elements.Num() : !Build.Elements.IsValidIndex(ChangingCorner))))
	{
		StopChoosingElement();
	}

	const bool bHeld = HoldButton->IsPressed() && HoldButton->IsHovered();
	bHoldSpent = bHoldSpent && HoldButton->IsPressed();
	if (!bHeld || bHoldSpent || !CanConfirmElement())
	{
		HoldTime = FMath::Max(HoldTime - DeltaSeconds * 3.0f, 0.0f);
		return;
	}

	HoldTime += DeltaSeconds;
	if (HoldTime >= AltarHold)
	{
		HoldTime = AltarHold;
		bHoldSpent = true;
		ConfirmElement();
	}
}

void SMageHud::OnAltarNodePressed(int32 Index)
{
	const FAltarNode Node = GetAltarNode(Index);
	if (Node.State == EAltarNode::Free)
	{
		StopChoosingElement();
		AddingCorner = Index;
	}
	else if (Node.State == EAltarNode::Choice)
	{
		NewJoined = GetBuild().Elements[AltarSides[Index - FMageBuild::MaxElements].X];
		HoldTime = 0.0f;
	}
	else if (Node.State == EAltarNode::Owned && Node.Class != EMageClass::Count && !IsChoosingElement() && GetPlayer())
	{
		const_cast<AMageCharacter*>(GetPlayer())->ServerChooseAbility(AltarSlot, Node.Class);
	}
}

FText SMageHud::DescribeAltarNode(int32 Index) const
{
	const FAltarNode Node = GetAltarNode(Index);
	switch (Node.State)
	{
	case EAltarNode::Free:
		return IsChoosingElement() ? FText::GetEmpty() : LOCTEXT("AddElement", "Add element");
	case EAltarNode::NeedsLevel:
		return FText::Format(LOCTEXT("ElementLevel", "Level {0}"), GetElementLevel(Index));
	case EAltarNode::Choice:
		return NewJoined == EMageClass::Count ? LOCTEXT("ChooseSide", "Choose") : LOCTEXT("ChangeSide", "Choose instead");
	case EAltarNode::Closed:
		return LOCTEXT("ClosedSide", "Closed");
	default:
		return Node.Class == EMageClass::Count ? LOCTEXT("ComingSoon", "Coming soon")
			: FText::FromString(MageClasses::GetInfo(Node.Class).Slots[static_cast<int32>(AltarSlot)].Name);
	}
}

TSharedRef<SWidget> SMageHud::MakeAltarNode(int32 Index)
{
	const auto IsChosen = [this, Index]
	{
		const FAltarNode Node = GetAltarNode(Index);
		return Node.State == EAltarNode::Owned && Node.Class != EMageClass::Count && !IsChoosingElement() && GetBuild().GetSource(AltarSlot) == Node.Class;
	};
	const TSharedRef<SWidget> Face = SNew(SBox).WidthOverride(AltarNodeSize).HeightOverride(AltarNodeSize)
	[
		SNew(SBorder).BorderImage(&AltarBack).Padding(0.0f)
		.OnMouseButtonDown_Lambda([this, Index](const FGeometry&, const FPointerEvent& Event)
		{
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				OnAltarNodePressed(Index);
			}
			return FReply::Handled();
		})
		.OnMouseDoubleClick_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot().Padding(3.0f)
			[
				SNew(SImage).Image(&AltarFill)
				.ColorAndOpacity_Lambda([this, Index]
				{
					const FAltarNode Node = GetAltarNode(Index);
					const float Light = Node.State == EAltarNode::Closed ? 0.04f : Node.State == EAltarNode::Choice ? 0.25f
						: Node.Class == EMageClass::Count ? 0.3f : 0.45f;
					return FLinearColor(Node.Color.R * Light, Node.Color.G * Light, Node.Color.B * Light);
				})
			]
			+ SOverlay::Slot().Padding(12.0f)
			[
				SNew(SMageIcon)
				.Image_Lambda([this, Index] { const EMageClass Class = GetAltarNode(Index).Class; return Class == EMageClass::Count ? nullptr : GetIcon(GetElementIcon(Class)); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(24)).ColorAndOpacity(PaleGold)
				.Text_Lambda([this, Index]
				{
					const FAltarNode Node = GetAltarNode(Index);
					return Node.State == EAltarNode::Free ? INVTEXT("+") : Node.State != EAltarNode::NeedsLevel && Node.Class == EMageClass::Count ? INVTEXT("?") : FText::GetEmpty();
				})
			]
			+ SOverlay::Slot()
			[
				// One for each color, because the tint of an image does not reach its outline
				SNew(SImage).Visibility(EVisibility::HitTestInvisible)
				.Image_Lambda([this, Index, IsChosen]
				{
					const EAltarNode State = GetAltarNode(Index).State;
					const bool bCallsForClick = State == EAltarNode::Choice || Index == ChangingCorner || (State == EAltarNode::Free && !IsChoosingElement());
					return IsChosen() ? &AltarChosenRing : AltarNodes[Index]->IsHovered() ? &AltarHoverRing : bCallsForClick ? &AltarCallRing : &AltarRing;
				})
			]
		]
	];
	AltarNodes[Index] = Face;

	return SNew(SVerticalBox)
		.Visibility_Lambda([this, Index] { return GetAltarNode(Index).State == EAltarNode::Hidden ? EVisibility::Hidden : EVisibility::SelfHitTestInvisible; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Face ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 2.0f, 0.0f, 0.0f)
		[
			// On a dark background, because the lines pass behind
			SNew(SBorder).BorderImage(&AltarLabel).Padding(5.0f, 1.0f)
			.Visibility_Lambda([this, Index] { return GetAltarNode(Index).Name.IsEmpty() && DescribeAltarNode(Index).IsEmpty() ? EVisibility::Hidden : EVisibility::HitTestInvisible; })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(13))
					.Visibility_Lambda([this, Index] { return GetAltarNode(Index).Name.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
					.ColorAndOpacity_Lambda([this, Index] { return GetAltarNode(Index).State == EAltarNode::Closed ? FLinearColor(0.4f, 0.4f, 0.42f) : FLinearColor::White; })
					.Text_Lambda([this, Index] { return FText::FromString(GetAltarNode(Index).Name); })
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(11, false))
					.ColorAndOpacity_Lambda([IsChosen] { return IsChosen() ? FLinearColor(1.0f, 0.8f, 0.1f) : FLinearColor(0.7f, 0.7f, 0.75f); })
					.Text_Lambda([this, Index] { return DescribeAltarNode(Index); })
				]
			]
		];
}

TSharedRef<SWidget> SMageHud::MakeAltar()
{
	constexpr float NodeWidth = 150.0f;
	const TSharedRef<SOverlay> Triangle = SNew(SOverlay);
	const auto GetProgress = [this](int32 Node)
	{
		const EAltarNode State = GetAltarNode(Node).State;
		return State == EAltarNode::Owned ? 1.0f : State == EAltarNode::New ? HoldTime / AltarHold : 0.0f;
	};
	for (int32 Side = 0; Side < UE_ARRAY_COUNT(AltarSides); ++Side)
	{
		// While an element is added, the color of both corners flows to the middle, and from there to the center
		const int32 Node = FMageBuild::MaxElements + Side;
		for (const int32 Corner : { AltarSides[Side].X, AltarSides[Side].Y })
		{
			Triangle->AddSlot()
			[
				SNew(SMageLink).From(AltarPlaces[Corner]).To(AltarPlaces[Node]).Visibility(EVisibility::HitTestInvisible)
				.Color_Lambda([this, Corner] { return GetAltarNode(Corner).Color; })
				.Fraction_Lambda([GetProgress, Node] { return GetProgress(Node) * 2.0f; })
			];
		}
		Triangle->AddSlot()
		[
			SNew(SMageLink).From(AltarPlaces[Node]).To(AltarPlaces[AltarCenter])
			.Visibility_Lambda([this, Node]
			{
				const EAltarNode State = GetAltarNode(Node).State;
				return GetAltarNode(AltarCenter).State != EAltarNode::Hidden && (State == EAltarNode::Owned || State == EAltarNode::New) ? EVisibility::HitTestInvisible : EVisibility::Hidden;
			})
			.Color_Lambda([this, Node] { return GetAltarNode(Node).Color; })
			.Fraction_Lambda([GetProgress] { return GetProgress(AltarCenter) * 2.0f - 1.0f; })
		];
	}
	for (int32 Index = 0; Index < AltarNodeCount; ++Index)
	{
		Triangle->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
		.Padding(AltarPlaces[Index].X - NodeWidth * 0.5f, AltarPlaces[Index].Y - AltarNodeSize * 0.5f, 0.0f, 0.0f)
		[ SNew(SBox).WidthOverride(NodeWidth)[ MakeAltarNode(Index) ] ];
	}

	// On the outer side of each corner, where no line passes
	const FVector2f ChangePlaces[] = { { 376.0f, 12.0f }, { 22.0f, 222.0f }, { 566.0f, 222.0f } };
	for (int32 Corner = 0; Corner < FMageBuild::MaxElements; ++Corner)
	{
		Triangle->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(ChangePlaces[Corner].X, ChangePlaces[Corner].Y, 0.0f, 0.0f)[ MakeChangeButton(Corner) ];
	}

	// Hidden instead of collapsed, so that the window keeps its size
	const auto Shown = [this](bool bChoosing)
	{
		return TAttribute<EVisibility>::CreateLambda([this, bChoosing] { return IsChoosingElement() == bChoosing ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; });
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[ SNew(SBox).WidthOverride(660.0f).HeightOverride(376.0f)[ Triangle ] ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
		[
			SNew(SBox).HeightOverride(184.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(false))[ MakeAbilityChoice() ] ]
				+ SOverlay::Slot()[ SNew(SBox).Visibility(Shown(true))[ MakeElementChoice() ] ]
			]
		];
}

TSharedRef<SWidget> SMageHud::MakeChangeButton(int32 Corner)
{
	return SNew(SBox).WidthOverride(72.0f).HeightOverride(28.0f)
	.Visibility_Lambda([this, Corner] { return GetBuild().Elements.IsValidIndex(Corner) && !IsChoosingElement() ? EVisibility::SelfHitTestInvisible : EVisibility::Hidden; })
	[
		SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Corner]
		{
			StopChoosingElement();
			ChangingCorner = Corner;
			return FReply::Handled();
		})
		[ SNew(STextBlock).Font(Font(11)).ColorAndOpacity(PaleGold).Text(LOCTEXT("ChangeElement", "Change")) ]
	];
}

TSharedRef<SWidget> SMageHud::MakeAbilityChoice()
{
	const FText Keys[] = { INVTEXT("LMB"), INVTEXT("RMB"), INVTEXT("Q"), INVTEXT("E") };
	const TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < static_cast<int32>(EMageAbilitySlot::Count); ++Index)
	{
		const EMageAbilitySlot Slot = static_cast<EMageAbilitySlot>(Index);
		Buttons->AddSlot().FillWidth(1.0f).Padding(4.0f, 0.0f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.OnClicked_Lambda([this, Slot] { AltarSlot = Slot; return FReply::Handled(); })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(Keys[Index]) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SNew(STextBlock).Font(Font(12)).Text_Lambda([this, Slot] { return FText::FromString(GetSlotInfo(Slot).Name); }) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Font(Font(11, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
						.Text_Lambda([this, Slot] { return FText::FromString(MageClasses::GetInfo(GetBuild().GetSource(Slot)).Name); })
					]
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(&ActiveFrame)
				.Visibility_Lambda([this, Slot] { return AltarSlot == Slot ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
		];
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font(12, false)).Justification(ETextJustify::Center).LineHeightPercentage(1.2f)
			.Text_Lambda([this] { return DescribeAltarChoice(); })
		]
		+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).HeightOverride(78.0f)[ Buttons ] ];
}

FText SMageHud::DescribeAltarChoice() const
{
	// What is under the cursor, or otherwise what the chosen button casts now
	EMageClass Source = GetBuild().GetSource(AltarSlot);
	const TSharedPtr<SWidget>* Hovered = Algo::FindByPredicate(AltarNodes, [](const TSharedPtr<SWidget>& Node) { return Node->IsHovered(); });
	if (Hovered)
	{
		const int32 Index = static_cast<int32>(Hovered - AltarNodes);
		const FAltarNode Node = GetAltarNode(Index);
		const FText Name = FText::FromString(Node.Name);
		switch (Node.State)
		{
		case EAltarNode::Free:
			return LOCTEXT("FreeHelp", "Click to add another element");
		case EAltarNode::NeedsLevel:
			return FText::Format(LOCTEXT("LevelHelp", "You can add another element at level {0}"), GetElementLevel(Index));
		case EAltarNode::Closed:
			return FText::Format(LOCTEXT("ClosedHelp", "{0} is closed: {1} already forms a pair with {2}"), Name,
				FText::FromString(GetAltarNode(2).Name), FText::FromString(MageClasses::GetInfo(GetBuild().Joined).Name));
		default:
			if (Node.Class == EMageClass::Count)
			{
				return FText::Format(LOCTEXT("SoonHelp", "{0} is yours, but its abilities are coming soon"), Name);
			}
			Source = Node.Class;
		}
	}

	const FMageClassInfo Info = MageClasses::GetInfo(Source);
	const FMageSlotInfo& Slot = Info.Slots[static_cast<int32>(AltarSlot)];
	const UMageAbility* Ability = Slot.Ability.GetDefaultObject();
	return FText::Format(LOCTEXT("AbilityHelp", "{0}  -  {1}\n{2}\nDamage {3}   Mana {4}   Cooldown {5} s"), FText::FromString(Slot.Name), FText::FromString(Info.Name),
		FText::FromString(Slot.Description), FMath::RoundToInt(Ability->GetDamageFor(GetPlayer())), Ability->GetManaCost(), Decimals(Ability->GetCooldownFor(GetPlayer())));
}

TSharedRef<SWidget> SMageHud::MakeElementChoice()
{
	const TSharedRef<SHorizontalBox> Choices = SNew(SHorizontalBox);
	for (const EMageClass Element : { EMageClass::Fire, EMageClass::Water, EMageClass::Earth, EMageClass::Wind })
	{
		Choices->AddSlot().AutoWidth().Padding(4.0f, 0.0f)
		[
			SNew(SBox).WidthOverride(130.0f).HeightOverride(46.0f)
			.Visibility_Lambda([this, Element] { return GetBuild().Elements.Contains(Element) ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.OnClicked_Lambda([this, Element]
					{
						NewElement = Element;
						NewJoined = EMageClass::Count;
						HoldTime = 0.0f;
						return FReply::Handled();
					})
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(28.0f).HeightOverride(28.0f)[ SNew(SMageIcon).Image(GetIcon(GetElementIcon(Element))) ] ]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.0f, 0.0f, 0.0f, 0.0f)
						[ SNew(STextBlock).Font(Font(14)).Text(FText::FromString(MageClasses::GetInfo(Element).Name)) ]
					]
				]
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(&ActiveFrame)
					.Visibility_Lambda([this, Element] { return NewElement == Element ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				]
			]
		];
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Choices ]
		+ SVerticalBox::Slot().FillHeight(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font(12, false)).Justification(ETextJustify::Center).LineHeightPercentage(1.2f)
			.Text_Lambda([this] { return DescribeNewElement(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 10.0f, 0.0f)
			[
				SNew(SBox).WidthOverride(120.0f).HeightOverride(50.0f)
				[
					SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.OnClicked_Lambda([this] { StopChoosingElement(); return FReply::Handled(); })
					[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("CancelElement", "Cancel")) ]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(310.0f).HeightOverride(50.0f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SAssignNew(HoldButton, SButton).ButtonStyle(&ButtonStyle).IsFocusable(false)
						.IsEnabled_Lambda([this] { return CanConfirmElement(); })
					]
					+ SOverlay::Slot().Padding(3.0f)
					[
						SNew(SMageFill).Brush(&SlotFill).bHorizontal(true).Color(FLinearColor(0.85f, 0.55f, 0.12f, 0.7f)).Visibility(EVisibility::HitTestInvisible)
						.Fraction_Lambda([this] { return HoldTime / AltarHold; })
					]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(Font(15)).Visibility(EVisibility::HitTestInvisible)
						.Text_Lambda([this]
						{
							return IsAddingElement() ? LOCTEXT("HoldElement", "Hold to add it")
								: FText::Format(LOCTEXT("HoldChange", "Hold to change it: {0} gold"), GetChangePrice());
						})
						.ColorAndOpacity_Lambda([this] { return CanConfirmElement() ? PaleGold : FLinearColor(0.4f, 0.4f, 0.42f); })
					]
				]
			]
		];
}

FText SMageHud::DescribeNewElement() const
{
	if (const FMageBuild Now = GetBuild(); Now.Elements.IsValidIndex(ChangingCorner))
	{
		const FText Old = FText::FromString(MageClasses::GetInfo(Now.Elements[ChangingCorner]).Name);
		if (GetState() && GetState()->GetGold() < GetChangePrice())
		{
			return FText::Format(LOCTEXT("ChangePoor", "Changing {0} costs {1} gold, and you have {2}"), Old, GetChangePrice(), GetState()->GetGold());
		}
		return NewElement == EMageClass::Count ? FText::Format(LOCTEXT("ChangeHelp", "Choose the element that takes the place of {0}"), Old)
			: FText::Format(LOCTEXT("ChangeResult", "{0} takes the place of {1}, as shown above\nThe buttons that used what you lose change too"),
				FText::FromString(MageClasses::GetInfo(NewElement).Name), Old);
	}

	const FMageBuild Build = GetShownBuild();
	if (NewElement == EMageClass::Count)
	{
		return Build.Elements.Num() < 2 ? LOCTEXT("ChooseSecond", "Choose your second element") : LOCTEXT("ChooseThird", "Choose your third element");
	}

	const auto Name = [](const FString& Text, EMageClass Result)
	{
		return Result == EMageClass::Count ? FText::Format(LOCTEXT("SoonName", "{0} (coming soon)"), FText::FromString(Text)) : FText::FromString(Text);
	};
	const FText Element = FText::FromString(MageClasses::GetInfo(NewElement).Name);
	if (Build.Elements.Num() == 2)
	{
		const FMagePair* Pair = Build.GetFirstPair();
		return !Pair ? FText::GetEmpty() : FText::Format(LOCTEXT("SecondHelp", "{0} = {1}\nYou also get every ability of {2}. You can change it later"),
			FText::FromString(Build.GetElementNames()), Name(Pair->Name, Pair->Result), Element);
	}

	const FMagePair* First = Build.GetFirstPair();
	const FMagePair* Second = Build.GetSecondPair();
	const FMageTriple* Triple = Build.GetTriple();
	if (!First || !Second || !Triple)
	{
		return FText::Format(LOCTEXT("ChoosePair", "Click on the pair that {0} forms: {1} or {2}\nThe other one will stay closed"), Element,
			FText::FromString(GetAltarNode(4).Name), FText::FromString(GetAltarNode(5).Name));
	}
	return FText::Format(LOCTEXT("ThirdHelp", "{0} + {1} = {2}\nYou also get every ability of {3}. You can change it later"),
		FText::FromString(First->Name), FText::FromString(Second->Name), Name(Triple->Name, Triple->Result), Element);
}

TSharedRef<SWidget> SMageHud::MakeCooking()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this] { return FText::Format(LOCTEXT("CookingLevel", "Cooking level: {0}"), GetState() ? GetState()->GetTrade(EMageTrade::Cooking).Level : 1); })
		];
	for (const EMageFood Dish : MageFood::Dishes)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(12, false))
				.Text_Lambda([this, Dish]
				{
					const EMageFood Ingredient = MageFood::GetIngredient(Dish);
					return FText::FromString(FString::Printf(TEXT("%s   (you have %d)\n%s: %d of %d"), *MageFood::GetName(Dish), GetFood(Dish),
						*MageFood::GetName(Ingredient), GetFood(Ingredient), MageFood::IngredientsPerDish));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(84.0f).HeightOverride(44.0f)
				[
					SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.IsEnabled_Lambda([this, Dish] { return GetState() && GetState()->CanCook(Dish); })
					.OnClicked_Lambda([this, Dish]
					{
						if (AMagePlayerController* Player = HUD.IsValid() ? Cast<AMagePlayerController>(HUD->GetOwningPlayerController()) : nullptr)
						{
							Player->ServerCook(Dish);
						}
						return FReply::Handled();
					})
					[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Cook", "Cook")) ]
				]
			]
		];
	}
	List->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
		.Text_Lambda([this]
		{
			const int32 Level = GetState() ? GetState()->GetTrade(EMageTrade::Cooking).Level : 1;
			return FText::Format(LOCTEXT("MealHelp", "Every dish recovers {0} % of your life\nin {1} seconds. Press R to eat.\nEach cooking level adds 1 %"),
				FMath::RoundToInt(MageFood::GetHealedLife(Level) * 100.0f), FMath::RoundToInt(MageFood::HealingTime));
		})
	];
	return List;
}

int32 SMageHud::GetFood(EMageFood Kind) const
{
	return GetState() ? GetState()->GetFood(Kind) : 0;
}

EMageFood SMageHud::GetNextDish() const
{
	return GetState() ? GetState()->GetNextDish() : EMageFood::Count;
}

bool SMageHud::IsFusing() const
{
	return HUD.IsValid() && HUD->GetPanel() == EMagePanel::Fusion;
}

bool SMageHud::IsUpgrading() const
{
	return HUD.IsValid() && HUD->GetPanel() == EMagePanel::Upgrade;
}

bool SMageHud::IsCrafting() const
{
	return HUD.IsValid() && HUD->IsCrafting();
}

bool SMageHud::IsStashOpen() const
{
	return HUD.IsValid() && HUD->GetPanel() == EMagePanel::Stash;
}

bool SMageHud::IsShopOpen() const
{
	return HUD.IsValid() && HUD->GetPanel() == EMagePanel::Shop;
}

FMageItem SMageHud::GetMainItem() const
{
	return HUD.IsValid() ? GetItem(HUD->GetMainIndex(), HUD->IsMainWorn() ? EMageStorage::Equipment : EMageStorage::Bag) : FMageItem();
}

FMageItem SMageHud::GetMaterial(int32 Place) const
{
	const int32 Index = HUD.IsValid() ? HUD->GetMaterials()[Place] : INDEX_NONE;
	return GetState() && GetState()->IsFusionMaterial(HUD.IsValid() ? HUD->GetMainIndex() : INDEX_NONE, HUD.IsValid() && HUD->IsMainWorn(), Index)
		? GetItem(Index, EMageStorage::Bag) : FMageItem();
}

float SMageHud::GetFusionChance() const
{
	return GetState() ? MageItems::GetFusionChance(GetMainItem().Rarity, GetState()->GetTrade(EMageTrade::Crafting).Level) : 0.0f;
}

bool SMageHud::CanFuse() const
{
	return HUD.IsValid() && GetState() && GetState()->CanFuse(HUD->GetMainIndex(), HUD->IsMainWorn(), HUD->GetMaterials());
}

FText SMageHud::DescribeFusion() const
{
	const FMageItem Main = GetMainItem();
	if (Main.IsEmpty())
	{
		return LOCTEXT("FusionHelp", "Place first the piece you want to improve:\ndrag it here or press Ctrl + click on it");
	}
	if (!MageItems::CanBeFused(Main))
	{
		return FText::FromString(MageItems::GetName(Main) + TEXT("\nIt already has the best rarity"));
	}

	int32 Missing = 0;
	for (int32 Place = 0; Place < MageItems::FusionMaterials; ++Place)
	{
		Missing += GetMaterial(Place).IsEmpty() ? 1 : 0;
	}
	const FMageItem Fused = MageItems::GetFused(Main);
	return FText::FromString(FString::Printf(TEXT("%s  >  %s\n%s  >  %s\n%s"),
		*MageItems::GetName(Main), *MageItems::GetName(Fused), *MageItems::DescribeValue(Main), *MageItems::DescribeValue(Fused),
		*(Missing > 0 ? FString::Printf(TEXT("Place %d more of the same kind, rarity and tier"), Missing) : FString(TEXT("If it fails, only the materials are lost")))));
}

TSharedRef<SWidget> SMageHud::MakeItemLook(const TFunction<FMageItem()>& GetShown)
{
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SImage).Image_Lambda([this, GetShown]() -> const FSlateBrush*
			{
				const FMageItem Item = GetShown();
				return !Item.IsPiece() ? &SlotFrame : &RarityFrames[static_cast<int32>(Item.Rarity)];
			})
		]
		+ SOverlay::Slot().Padding(5.0f)
		[
			SNew(SMageIcon).Image_Lambda([this, GetShown]() -> const FSlateBrush*
			{
				const FMageItem Item = GetShown();
				return Item.IsEmpty() ? nullptr : GetIcon(GetIconName(Item));
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(7.0f, 3.0f)
		[
			SNew(STextBlock).Font(Font(11)).Text_Lambda([GetShown]
			{
				const FMageItem Item = GetShown();
				return Item.IsEmpty() ? FText::GetEmpty() : Item.IsStack() ? FText::AsNumber(Item.Amount) : FText::Format(LOCTEXT("CellLevel", "Lv {0}"), Item.Level);
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(6.0f, 2.0f)
		[
			SNew(STextBlock).Font(Font(9)).ColorAndOpacity(PaleGold).Text_Lambda([GetShown]
			{
				const FMageItem Item = GetShown();
				return Item.IsEmpty() ? FText::GetEmpty() : FText::Format(LOCTEXT("CellTier", "T{0}"), Item.Tier);
			})
		];
}

TSharedRef<SWidget> SMageHud::MakeDragged()
{
	return SNew(SBox).WidthOverride(DraggedSize).HeightOverride(DraggedSize)
		.Visibility_Lambda([this] { return Drag.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			MakeItemLook([this]
			{
				const TSharedPtr<FMageItemDrag> Dragged = Drag.Pin();
				return Dragged ? Dragged->Item : FMageItem();
			})
		];
}

TSharedRef<SWidget> SMageHud::MakeCell(int32 Index, EMageStorage Storage)
{
	const TSharedRef<SOverlay> Look = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.0f)
			// What is being dragged is only hinted in the space it comes from
			.ColorAndOpacity_Lambda([this, Index, Storage]
			{
				const TSharedPtr<FMageItemDrag> Dragged = Drag.Pin();
				return Dragged && Dragged->From == Storage && Dragged->Index == Index ? FLinearColor(1.0f, 1.0f, 1.0f, 0.3f) : FLinearColor::White;
			})
			[ MakeItemLook([this, Index, Storage] { return GetItem(Index, Storage); }) ]
		];
	if (Storage == EMageStorage::Equipment)
	{
		// And so is what goes in an empty slot
		Look->AddSlot().Padding(5.0f)
		[
			SNew(SMageIcon).Image(GetIcon(GetItemIcon(static_cast<EMageItemSlot>(Index)))).Color(FLinearColor(1.0f, 1.0f, 1.0f, 0.12f))
			.Visibility_Lambda([this, Index, Storage] { return GetItem(Index, Storage).IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		];
	}

	const TSharedRef<SWidget> Cell = SNew(SMageCell).Highlight(&HighlightFrame)
		.OnPressed([this, Index, Storage](const FPointerEvent& Event) { OnCellPressed(Event, Index, Storage); })
		.OnDragged([this, Index, Storage](const FPointerEvent& Event) -> TSharedPtr<FMageItemDrag>
		{
			const FMageItem Item = GetItem(Index, Storage);
			if (Item.IsEmpty())
			{
				return nullptr;
			}
			const TSharedRef<FMageItemDrag> Dragged = MakeShared<FMageItemDrag>(Storage, Index, Item, FVector2f(Event.GetScreenSpacePosition()));
			Drag = Dragged;
			return Dragged;
		})
		.CanDrop([this, Index, Storage](const FMageItemDrag& Dragged) { return GetState() && GetState()->CanMoveItem(Dragged.From, Dragged.Index, Storage, Index); })
		.OnDropped([this, Index, Storage](const FMageItemDrag& Dragged) { DropItem(Dragged, Storage, Index); })
		[ Look ];

	Look->AddSlot()
	[
		SNew(SImage).Image(&HighlightFrame)
		.Visibility_Lambda([this, Weak = TWeakPtr<SWidget>(Cell)] { return Details.Anchor.IsValid() && Details.Anchor == Weak.Pin() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
	];
	Look->AddSlot()
	[
		SNew(SImage).Image(&MainFrame)
		.Visibility_Lambda([this, Index, Storage]
		{
			return IsCrafting() && HUD->GetMainIndex() == Index && Storage == (HUD->IsMainWorn() ? EMageStorage::Equipment : EMageStorage::Bag)
				? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
	];
	if (Storage == EMageStorage::Bag)
	{
		Look->AddSlot()
		[
			SNew(SImage).Image(&MaterialFrame)
			.Visibility_Lambda([this, Index]
			{
				return (IsFusing() && HUD->GetMaterials().Contains(Index)) || (IsCrafting() && HUD->IsResourcePlaced() && HUD->IsUpgradeResource(GetItem(Index, EMageStorage::Bag)))
					? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
		];
	}
	Cells.Add({ Cell, Index, Storage });
	return Cell;
}

FMageItem SMageHud::GetItem(int32 Index, EMageStorage Storage) const
{
	const AMagePlayerState* State = GetState();
	return State && State->GetStorage(Storage).IsValidIndex(Index) ? State->GetStorage(Storage)[Index] : FMageItem();
}

void SMageHud::OnCellPressed(const FPointerEvent& Event, int32 Index, EMageStorage Storage)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && Event.IsControlDown())
	{
		SendItem(Index, Storage);
	}
	else if (GetController() && Storage == EMageStorage::Bag && Event.GetEffectingButton() == EKeys::RightMouseButton && Event.IsShiftDown())
	{
		if (IsFusing() && HUD->GetMaterials().Contains(Index))
		{
			HUD->SetMaterial(HUD->GetMaterials().Find(Index), INDEX_NONE);
		}
		else if (IsCrafting() && !HUD->IsMainWorn() && HUD->GetMainIndex() == Index)
		{
			HUD->ChoosePiece(INDEX_NONE, false);
		}
		GetController()->ServerDestroyItem(Index);
	}
}

void SMageHud::SendItem(int32 Index, EMageStorage Storage)
{
	const FMageItem Item = GetItem(Index, Storage);
	if (Item.IsEmpty() || !GetController())
	{
		return;
	}

	if (IsShopOpen() && Storage == EMageStorage::Bag)
	{
		SellItem(Index, Item);
		return;
	}
	// The resources cannot be worn
	if (Item.IsStack() && !IsStashOpen() && !IsUpgrading())
	{
		return;
	}
	if (IsCrafting())
	{
		HUD->PlacePiece(Index, Storage == EMageStorage::Equipment);
		return;
	}
	const EMageStorage To = IsStashOpen() ? (Storage == EMageStorage::Stash ? EMageStorage::Bag : EMageStorage::Stash)
		: Storage == EMageStorage::Equipment ? EMageStorage::Bag : EMageStorage::Equipment;
	// The server chooses the space, since several can be sent before the first one arrives
	GetController()->ServerMoveItem(Storage, Index, Item, To, INDEX_NONE);
}

void SMageHud::DropItem(const FMageItemDrag& Dragged, EMageStorage Storage, int32 Index)
{
	if (!GetController())
	{
		return;
	}

	GetController()->ServerMoveItem(Dragged.From, Dragged.Index, Dragged.Item, Storage, Index);
	if (IsCrafting())
	{
		HUD->FollowMove(Dragged.From, Dragged.Index, Storage, Index);
	}
}

TSharedRef<SWidget> SMageHud::MakeSkills()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 14.0f, 0.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ MakeCombatSkills() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[ MakeTrades(LOCTEXT("CraftingSkills", "Crafting"), { EMageTrade::Crafting, EMageTrade::Cooking }) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(14.0f, 0.0f, 0.0f, 0.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[ MakeTrades(LOCTEXT("GatheringSkills", "Gathering"), { EMageTrade::Mining, EMageTrade::Logging, EMageTrade::Harvesting, EMageTrade::Skinning }) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[ MakeTrades(LOCTEXT("RefiningSkills", "Refining"), { EMageTrade::Smelting, EMageTrade::Woodworking, EMageTrade::Weaving, EMageTrade::Leatherworking }) ]
		];
}

TSharedRef<SWidget> SMageHud::MakeCombatSkills()
{
	// The abilities have no level of their own: it is that of the mage
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("CombatSkills", "Combat")) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
			[ SNew(STextBlock).Font(Font(12)).Text_Lambda([this] { return FText::Format(LOCTEXT("MageLevel", "Mage level {0}"), GetState() ? GetState()->GetMageLevel() : 1); }) ]
		];
	const FText Keys[] = { LOCTEXT("LeftClick", "Left click"), LOCTEXT("RightClick", "Right click"), INVTEXT("Q"), INVTEXT("E") };
	for (int32 Index = 0; Index < static_cast<int32>(EMageAbilitySlot::Count); ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Font(13))
				.Text_Lambda([this, Index, Key = Keys[Index]] { return FText::Format(INVTEXT("{0}  ({1})"), FText::FromString(GetSlotInfo(static_cast<EMageAbilitySlot>(Index)).Name), Key); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(11, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
				.Text_Lambda([this, Index]
				{
					const UMageAbility* Ability = GetSlotInfo(static_cast<EMageAbilitySlot>(Index)).Ability.GetDefaultObject();
					return FText::Format(LOCTEXT("SkillValues", "Damage {0}   Mana {1}   Cooldown {2} s"),
						FMath::RoundToInt(Ability->GetDamageFor(GetPlayer())), Ability->GetManaCost(), Decimals(Ability->GetCooldownFor(GetPlayer())));
				})
			]
		];
	}
	return List;
}

TSharedRef<SWidget> SMageHud::MakeTrades(const FText& Title, const TArray<EMageTrade>& Shown)
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(Title) ];
	for (const EMageTrade Trade : Shown)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 10.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)[ SNew(STextBlock).Font(Font(13)).Text(FText::FromString(MageTrades::GetName(Trade))) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[ SNew(STextBlock).Font(Font(12)).Text_Lambda([this, Trade] { return FText::Format(LOCTEXT("TradeLevel", "Level {0}"), GetTrade(Trade).Level); }) ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
			[
				SNew(SBox).HeightOverride(6.0f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[ SNew(SImage).Image(&BarFill).ColorAndOpacity(FLinearColor(0.08f, 0.08f, 0.1f)) ]
					+ SOverlay::Slot()
					[
						SNew(SMageFill).Brush(&BarFill).bHorizontal(true).Color(FLinearColor(0.85f, 0.55f, 0.12f))
						.Fraction_Lambda([this, Trade]
						{
							const FMageTradeProgress Progress = GetTrade(Trade);
							return Progress.Level >= FMageTradeProgress::MaxLevel ? 1.0f
								: static_cast<float>(Progress.Experience) / FMageTradeProgress::GetExperienceToNextLevel(Progress.Level);
						})
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(STextBlock).Font(Font(11, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
					.Text_Lambda([this, Trade] { return DescribeTrade(Trade, GetTrade(Trade).Level); })
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(STextBlock).Font(Font(11, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
					.Text_Lambda([this, Trade]
					{
						const FMageTradeProgress Progress = GetTrade(Trade);
						return Progress.Level >= FMageTradeProgress::MaxLevel ? LOCTEXT("HighestTrade", "Highest")
							: FText::Format(LOCTEXT("TradeExperience", "{0} / {1} XP"), Progress.Experience, FMageTradeProgress::GetExperienceToNextLevel(Progress.Level));
					})
				]
			]
		];
	}
	return List;
}

FText SMageHud::DescribeTrade(EMageTrade Trade, int32 Level)
{
	const auto Percent = [](float Fraction) { return FMath::RoundToInt(Fraction * 100.0f); };
	switch (Trade)
	{
	case EMageTrade::Crafting:
		return FText::Format(LOCTEXT("CraftingValue", "Fusion chance +{0} %"), Level - 1);
	case EMageTrade::Cooking:
		return FText::Format(LOCTEXT("CookingValue", "Food recovers {0} %"), Percent(MageFood::GetHealedLife(Level)));
	case EMageTrade::Mining:
	case EMageTrade::Logging:
	case EMageTrade::Harvesting:
	case EMageTrade::Skinning:
		return FText::Format(LOCTEXT("GatheringValue", "Time {0} s   Extra {1} %"), Decimals(MageResources::GetGatheringTime(Level)), Percent(MageResources::GetExtraChance(Level)));
	default:
		return FText::Format(LOCTEXT("RefiningValue", "Success {0} %"), Percent(MageResources::GetRefiningChance(Level)));
	}
}

FMageTradeProgress SMageHud::GetTrade(EMageTrade Trade) const
{
	return GetState() ? GetState()->GetTrade(Trade) : FMageTradeProgress();
}

int32 SMageHud::CountResource(EMageResource Resource, int32 Tier) const
{
	return GetState() ? GetState()->CountResource(Resource, Tier) : 0;
}

TSharedRef<SWidget> SMageHud::MakeCharacter()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(Font(13, false)).LineHeightPercentage(1.4f)
			.Text_Lambda([this]
			{
				const AMagePlayerState* State = GetState();
				FString Bonuses;
				for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
				{
					if (const FMageItem Item = GetItem(Index, EMageStorage::Equipment); !Item.IsEmpty())
					{
						Bonuses += TEXT("\n") + MageItems::DescribeValue(Item);
					}
				}
				return FText::Format(LOCTEXT("CharacterValues", "Elements:  {0}\nLevel:  {1}\nLife:  {2} / {3}\nMana:  {4} / {5}\nPower:  {6}{7}"),
					FText::FromString(GetBuild().GetElementNames()), State ? State->GetMageLevel() : 1,
					FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetHealthAttribute())), FMath::RoundToInt(GetAttribute(UMageAttributeSet::GetMaxHealthAttribute())),
					FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetManaAttribute())), FMath::RoundToInt(GetAttribute(UMageAttributeSet::GetMaxManaAttribute())), State ? State->GetPower() : 0, FText::FromString(Bonuses));
			})
		];
}

const AMageCharacter* SMageHud::GetPlayer() const
{
	return HUD.IsValid() ? Cast<AMageCharacter>(HUD->GetOwningPawn()) : nullptr;
}

const AMagePlayerState* SMageHud::GetState() const
{
	const APlayerController* Owner = HUD.IsValid() ? HUD->GetOwningPlayerController() : nullptr;
	return Owner ? Owner->GetPlayerState<AMagePlayerState>() : nullptr;
}

AMagePlayerController* SMageHud::GetController() const
{
	return HUD.IsValid() ? Cast<AMagePlayerController>(HUD->GetOwningPlayerController()) : nullptr;
}

FMageBuild SMageHud::GetBuild() const
{
	return GetPlayer() ? GetPlayer()->GetBuild() : FMageBuild();
}

FMageSlotInfo SMageHud::GetSlotInfo(EMageAbilitySlot Slot) const
{
	return MageClasses::GetSlot(GetBuild(), Slot);
}

float SMageHud::GetAttribute(const FGameplayAttribute& Attribute) const
{
	const AMageCharacter* Player = GetPlayer();
	return Player ? Player->GetAbilitySystemComponent()->GetNumericAttribute(Attribute) : 0.0f;
}

bool SMageHud::CanPay(EMageAbilitySlot Slot) const
{
	return GetAttribute(UMageAttributeSet::GetManaAttribute()) >= GetSlotInfo(Slot).Ability.GetDefaultObject()->GetManaCost();
}

float SMageHud::GetReadiness(EMageAbilitySlot Slot, float& OutRemaining) const
{
	float Duration = 0.0f;
	const AMageCharacter* Player = GetPlayer();
	OutRemaining = Player ? Player->GetSlotCooldown(Slot, Duration) : 0.0f;
	return Duration > 0.0f ? 1.0f - OutRemaining / Duration : 1.0f;
}

bool SMageHud::IsZoneCompleted() const
{
	const AMageCharacter* Player = GetPlayer();
	const AMagePlayerState* State = GetState();
	if (Player && State)
	{
		for (const AMageHuntingZone* Zone : TActorRange<AMageHuntingZone>(Player->GetWorld()))
		{
			if (State->GetMageLevel() >= Zone->MaxLevel && Zone->Contains(Player->GetActorLocation()))
			{
				return true;
			}
		}
	}
	return false;
}

#undef LOCTEXT_NAMESPACE
