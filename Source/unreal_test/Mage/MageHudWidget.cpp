#include "MageHudWidget.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageHUD.h"
#include "MageHuntingZone.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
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
}

void SMageHud::Construct(const FArguments& Args, AMageHUD* InHUD)
{
	HUD = InHUD;

	const FLinearColor Edge(0.35f, 0.3f, 0.2f);
	ButtonStyle
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.035f, 0.9f), 8.0f, Edge, 2.0f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.08f, 0.14f, 0.95f), 8.0f, PaleGold, 2.0f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.01f, 0.02f, 0.95f), 8.0f, PaleGold, 2.0f))
		.SetNormalPadding(FMargin(0.0f))
		.SetPressedPadding(FMargin(0.0f));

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

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.0f, 0.0f, 0.0f, 20.0f)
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
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.0f, 0.0f, 0.0f, 14.0f)
			[
				SNew(SOverlay)
				.Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Inventory", "Inventory"), EMagePanel::Inventory, MakeInventory()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Skills", "Skills"), EMagePanel::Skills, MakeSkills()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Character", "Character"), EMagePanel::Character, MakeCharacter()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Fusion", "Fusion"), EMagePanel::Fusion, MakeFusion()) ]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[ MakePanel(LOCTEXT("Cooking", "Cooking"), EMagePanel::Cooking, MakeCooking()) ]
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
						const FLinearColor Color = GetClass().Color;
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
					.Text_Lambda([this, Index] { return FText::AsNumber(FMath::RoundToInt(GetClass().Slots[Index].Ability.GetDefaultObject()->GetManaCost())); })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 3.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock).Font(Font(12))
			.Text_Lambda([this, Index] { return FText::FromString(GetClass().Slots[Index].Name); })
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

TSharedRef<SWidget> SMageHud::MakePanel(const FText& Title, EMagePanel Panel, const TSharedRef<SWidget>& Content)
{
	return SNew(SBox).WidthOverride(380.0f)
	.Visibility_Lambda([this, Panel] { return HUD.IsValid() && HUD->GetPanel() == Panel ? EVisibility::Visible : EVisibility::Collapsed; })
	[
		SNew(SBorder).BorderImage(&PanelFrame).Padding(20.0f)
		// Otherwise clicking on the panel would also cast
		.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 14.0f)
			[ SNew(STextBlock).Font(Font(18)).ColorAndOpacity(PaleGold).Text(Title) ]
			+ SVerticalBox::Slot().AutoHeight()[ Content ]
		]
	];
}

TSharedRef<SWidget> SMageHud::MakeItems()
{
	const TSharedRef<SUniformGridPanel> Worn = SNew(SUniformGridPanel).SlotPadding(FMargin(3.0f));
	for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
	{
		Worn->AddSlot(Index % 5, Index / 5)[ MakeCell(Index, true) ];
	}
	Worn->AddSlot(4, 1)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
		+ SOverlay::Slot().Padding(3.0f)
		[
			SNew(SImage).Image(&SlotFill)
			.ColorAndOpacity_Lambda([this] { return GetNextDish() == EMageFood::Count ? FLinearColor::Transparent : MageFood::GetColor() * 0.4f; })
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font(9)).Justification(ETextJustify::Center).AutoWrapText(true)
			.ColorAndOpacity_Lambda([this] { return GetNextDish() == EMageFood::Count ? FLinearColor(0.35f, 0.35f, 0.35f) : FLinearColor::White; })
			.Text_Lambda([this]
			{
				const EMageFood Dish = GetNextDish();
				return Dish == EMageFood::Count ? LOCTEXT("Food", "Food") : FText::FromString(FString::Printf(TEXT("%s\nx%d"), *MageFood::GetName(Dish), GetFood(Dish)));
			})
		]
	];

	const TSharedRef<SUniformGridPanel> Bag = SNew(SUniformGridPanel).SlotPadding(FMargin(3.0f));
	for (int32 Index = 0; Index < MageItems::BagSize; ++Index)
	{
		Bag->AddSlot(Index % 5, Index / 5)[ MakeCell(Index, false) ];
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Worn ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 6.0f)[ SNew(STextBlock).Font(Font(13)).Text(LOCTEXT("Bag", "Bag")) ]
		+ SVerticalBox::Slot().AutoHeight()[ Bag ];
}

TSharedRef<SWidget> SMageHud::MakeInventory()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this] { return FText::Format(LOCTEXT("Power", "Power: {0}"), GetState() ? GetState()->GetPower() : 0); })
		]
		+ SVerticalBox::Slot().AutoHeight()[ MakeItems() ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
		[
			SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(MageFood::GetColor())
			.Text_Lambda([this]
			{
				return FText::FromString(FString::Printf(TEXT("Raw Chicken: %d     Raw Meat: %d\nRoast Chicken: %d     Grilled Meat: %d"),
					GetFood(EMageFood::RawChicken), GetFood(EMageFood::RawMeat), GetFood(EMageFood::RoastChicken), GetFood(EMageFood::GrilledMeat)));
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
		[
			// Always of the same height, so that the window does not move
			SNew(SBox).HeightOverride(66.0f)
			[ SNew(STextBlock).Font(Font(12, false)).Text_Lambda([this] { return DescribeHoveredItem(); }) ]
		];
}

TSharedRef<SWidget> SMageHud::MakeFusion()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this] { return FText::Format(LOCTEXT("CraftingLevel", "Crafting level: {0}"), GetState() ? GetState()->GetTrade(EMageTrade::Crafting).Level : 1); })
		]
		+ SVerticalBox::Slot().AutoHeight()[ MakeItems() ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 8.0f)
		[
			SNew(SBox).HeightOverride(126.0f)
			[ SNew(STextBlock).Font(Font(12, false)).Text_Lambda([this] { return DescribeFusion(); }) ]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(44.0f)
			[
				SNew(SButton).ButtonStyle(&ButtonStyle).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.IsEnabled_Lambda([this] { return CanFuse(); })
				.OnClicked_Lambda([this]
				{
					AMagePlayerController* Player = HUD.IsValid() ? Cast<AMagePlayerController>(HUD->GetOwningPlayerController()) : nullptr;
					if (Player && CanFuse())
					{
						Player->ServerFuse(HUD->GetMainIndex(), HUD->IsMainWorn(), GetItem(HUD->GetMainIndex(), HUD->IsMainWorn()));
					}
					return FReply::Handled();
				})
				[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Fuse", "Fuse")) ]
			]
		];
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

bool SMageHud::CanFuse() const
{
	return HUD.IsValid() && GetState() && GetState()->FindFusionMaterials(HUD->GetMainIndex(), HUD->IsMainWorn()).Num() >= MageItems::FusionMaterials;
}

FText SMageHud::DescribeFusion() const
{
	const FMageItem Main = HUD.IsValid() ? GetItem(HUD->GetMainIndex(), HUD->IsMainWorn()) : FMageItem();
	if (Main.IsEmpty())
	{
		return LOCTEXT("FusionHelp", "Click on the piece you want to improve.\nIt takes 3 more of the same kind and\nrarity from your bag.");
	}
	if (!MageItems::CanBeFused(Main))
	{
		return FText::FromString(MageItems::GetName(Main) + TEXT("\nIt already has the best rarity"));
	}

	const FMageItem Fused = MageItems::GetFused(Main);
	const int32 Materials = GetState()->FindFusionMaterials(HUD->GetMainIndex(), HUD->IsMainWorn()).Num();
	return FText::FromString(FString::Printf(TEXT("%s  >  %s\nNow:  %s\nAfter:  %s\nMaterials in the bag: %d of %d\nChance: %.0f %%\nIf it fails, only the materials are lost"),
		*MageItems::GetName(Main), *MageItems::GetName(Fused), *MageItems::DescribeValue(Main), *MageItems::DescribeValue(Fused),
		FMath::Min(Materials, MageItems::FusionMaterials), MageItems::FusionMaterials,
		MageItems::GetFusionChance(Main.Rarity, GetState()->GetTrade(EMageTrade::Crafting).Level) * 100.0f));
}

TSharedRef<SWidget> SMageHud::MakeCell(int32 Index, bool bEquipment)
{
	const TSharedRef<SWidget> Cell = SNew(SBox).WidthOverride(62.0f).HeightOverride(62.0f)
	[
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.0f)
		.OnMouseButtonDown_Lambda([this, Index, bEquipment](const FGeometry&, const FPointerEvent& Event) { return OnCellClicked(Event, Index, bEquipment); })
		// Otherwise the second click of a fast pair would reach the game
		.OnMouseDoubleClick_Lambda([this, Index, bEquipment](const FGeometry&, const FPointerEvent& Event) { return OnCellClicked(Event, Index, bEquipment); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SImage).Image(&SlotFrame) ]
			+ SOverlay::Slot().Padding(3.0f)
			[
				SNew(SImage).Image(&SlotFill)
				.ColorAndOpacity_Lambda([this, Index, bEquipment]
				{
					const FMageItem Item = GetItem(Index, bEquipment);
					return Item.IsEmpty() ? FLinearColor::Transparent : MageItems::GetColor(Item.Rarity) * 0.6f;
				})
			]
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(&MainFrame)
				.Visibility_Lambda([this, Index, bEquipment] { return IsFusing() && HUD->GetMainIndex() == Index && HUD->IsMainWorn() == bEquipment ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Font(9)).Justification(ETextJustify::Center).AutoWrapText(true)
				.ColorAndOpacity_Lambda([this, Index, bEquipment] { return GetItem(Index, bEquipment).IsEmpty() ? FLinearColor(0.35f, 0.35f, 0.35f) : FLinearColor::White; })
				.Text_Lambda([this, Index, bEquipment]
				{
					const FMageItem Item = GetItem(Index, bEquipment);
					return !Item.IsEmpty() ? FText::FromString(FString::Printf(TEXT("%s\nLv %d"), *MageItems::GetSlotName(Item.Slot), Item.Level))
						: bEquipment ? FText::FromString(MageItems::GetSlotName(static_cast<EMageItemSlot>(Index))) : FText::GetEmpty();
				})
			]
		]
	];
	Cells.Add({ Cell, Index, bEquipment });
	return Cell;
}

FMageItem SMageHud::GetItem(int32 Index, bool bEquipment) const
{
	const AMagePlayerState* State = GetState();
	const TArray<FMageItem>* From = !State ? nullptr : bEquipment ? &State->GetEquipment() : &State->GetBag();
	return From && From->IsValidIndex(Index) ? (*From)[Index] : FMageItem();
}

FReply SMageHud::OnCellClicked(const FPointerEvent& Event, int32 Index, bool bEquipment)
{
	AMagePlayerController* Player = HUD.IsValid() ? Cast<AMagePlayerController>(HUD->GetOwningPlayerController()) : nullptr;
	if (IsFusing())
	{
		HUD->ChoosePiece(Index, bEquipment);
	}
	else if (Player && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (bEquipment)
		{
			Player->ServerUnequip(static_cast<EMageItemSlot>(Index));
		}
		else
		{
			Player->ServerEquip(Index);
		}
	}
	else if (Player && !bEquipment && Event.GetEffectingButton() == EKeys::RightMouseButton && Event.IsShiftDown())
	{
		Player->ServerDestroyItem(Index);
	}
	return FReply::Handled();
}

FText SMageHud::DescribeHoveredItem() const
{
	for (const FCell& Cell : Cells)
	{
		const FMageItem Item = GetItem(Cell.Index, Cell.bEquipment);
		if (Item.IsEmpty() || !Cell.Widget->IsHovered())
		{
			continue;
		}

		const FString Text = FString::Printf(TEXT("%s, level %d   (power %d)\n%s\n"),
			*MageItems::GetName(Item), Item.Level, MageItems::GetPower(Item), *MageItems::DescribeValue(Item));
		const FMageItem Worn = GetItem(static_cast<int32>(Item.Slot), true);
		return FText::FromString(Text + (Cell.bEquipment ? TEXT("Click to take it off")
			: Worn.IsEmpty() ? TEXT("Nothing worn there") : TEXT("Now: ") + MageItems::DescribeValue(Worn)));
	}
	return LOCTEXT("BagHelp", "Click: put on or take off\nShift + right click: destroy");
}

TSharedRef<SWidget> SMageHud::MakeSkills()
{
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const FText Keys[] = { LOCTEXT("LeftClick", "Left click"), LOCTEXT("RightClick", "Right click"), INVTEXT("Q"), INVTEXT("E") };
	for (int32 Index = 0; Index < static_cast<int32>(EMageAbilitySlot::Count); ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(Font(13))
				.Text_Lambda([this, Index, Key = Keys[Index]] { return FText::Format(INVTEXT("{0}  ({1})"), FText::FromString(GetClass().Slots[Index].Name), Key); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.75f))
				.Text_Lambda([this, Index]
				{
					const UMageAbility* Ability = GetClass().Slots[Index].Ability.GetDefaultObject();
					return FText::Format(LOCTEXT("SkillValues", "Damage {0}     Mana {1}     Cooldown {2} s"),
						FMath::RoundToInt(Ability->GetDamageFor(GetPlayer())), Ability->GetManaCost(), Decimals(Ability->GetCooldownFor(GetPlayer())));
				})
			]
		];
	}

	List->AddSlot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 8.0f)
	[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(PaleGold).Text(LOCTEXT("Trades", "Secondary skills")) ];
	const TCHAR* Trades[] = { TEXT("Crafting"), TEXT("Cooking") };
	static_assert(UE_ARRAY_COUNT(Trades) == static_cast<int32>(EMageTrade::Count));
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Trades); ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
		[
			SNew(STextBlock).Font(Font(13))
			.Text_Lambda([this, Index, Name = FString(Trades[Index])]
			{
				const FMageTradeProgress Trade = GetState() ? GetState()->GetTrades()[Index] : FMageTradeProgress();
				return FText::FromString(Trade.Level >= FMageTradeProgress::MaxLevel ? FString::Printf(TEXT("%s:  level %d"), *Name, Trade.Level)
					: FString::Printf(TEXT("%s:  level %d   (%d / %d XP)"), *Name, Trade.Level, Trade.Experience, FMageTradeProgress::GetExperienceToNextLevel(Trade.Level)));
			})
		];
	}
	return List;
}

TSharedRef<SWidget> SMageHud::MakeCharacter()
{
	return SNew(STextBlock).Font(Font(13, false)).LineHeightPercentage(1.4f)
	.Text_Lambda([this]
	{
		const AMagePlayerState* State = GetState();
		FString Bonuses = State && State->HasPet() ? TEXT("\nPet:  Little Slime") : TEXT("");
		for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
		{
			if (const FMageItem Item = GetItem(Index, true); !Item.IsEmpty())
			{
				Bonuses += TEXT("\n") + MageItems::DescribeValue(Item);
			}
		}
		return FText::Format(LOCTEXT("CharacterValues", "Class:  {0}\nLevel:  {1}\nLife:  {2} / {3}\nMana:  {4} / {5}\nPower:  {6}{7}"),
			FText::FromString(GetClass().Name), State ? State->GetMageLevel() : 1,
			FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetHealthAttribute())), FMath::RoundToInt(GetAttribute(UMageAttributeSet::GetMaxHealthAttribute())),
			FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetManaAttribute())), FMath::RoundToInt(GetAttribute(UMageAttributeSet::GetMaxManaAttribute())), State ? State->GetPower() : 0, FText::FromString(Bonuses));
	});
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

FMageClassInfo SMageHud::GetClass() const
{
	const AMageCharacter* Player = GetPlayer();
	return MageClasses::GetInfo(Player ? Player->GetMageClass() : EMageClass::Fire);
}

float SMageHud::GetAttribute(const FGameplayAttribute& Attribute) const
{
	const AMageCharacter* Player = GetPlayer();
	return Player ? Player->GetAbilitySystemComponent()->GetNumericAttribute(Attribute) : 0.0f;
}

bool SMageHud::CanPay(EMageAbilitySlot Slot) const
{
	return GetAttribute(UMageAttributeSet::GetManaAttribute()) >= GetClass().Slots[static_cast<int32>(Slot)].Ability.GetDefaultObject()->GetManaCost();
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
