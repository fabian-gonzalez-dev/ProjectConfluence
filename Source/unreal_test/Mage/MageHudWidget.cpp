#include "MageHudWidget.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageHUD.h"
#include "MageHuntingZone.h"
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

TSharedRef<SWidget> SMageHud::MakeInventory()
{
	const TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(3.0f));
	for (int32 Index = 0; Index < 20; ++Index)
	{
		Grid->AddSlot(Index % 5, Index / 5)[ SNew(SBox).WidthOverride(60.0f).HeightOverride(60.0f)[ SNew(SImage).Image(&SlotFrame) ] ];
	}

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Grid ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 12.0f, 0.0f, 0.0f)
		[ SNew(STextBlock).Font(Font(12, false)).Text(LOCTEXT("NoItems", "Empty. Equipment is coming soon.")) ];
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
						Ability->GetDamage(), Ability->GetManaCost(), Ability->GetCooldownDuration());
				})
			]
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
		return FText::Format(LOCTEXT("CharacterValues", "Class:  {0}\nLevel:  {1}\nLife:  {2} / {3}\nMana:  {4} / {5}"),
			FText::FromString(GetClass().Name), State ? State->GetMageLevel() : 1,
			FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetHealthAttribute())), GetAttribute(UMageAttributeSet::GetMaxHealthAttribute()),
			FMath::CeilToInt(GetAttribute(UMageAttributeSet::GetManaAttribute())), GetAttribute(UMageAttributeSet::GetMaxManaAttribute()));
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
