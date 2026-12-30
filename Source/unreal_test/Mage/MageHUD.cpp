#include "MageHUD.h"
#include "AbilitySystemComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "MageAltar.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageHudWidget.h"
#include "MageLoot.h"
#include "MagePlayerState.h"
#include "MageTags.h"

void AMageHUD::BeginPlay()
{
	Super::BeginPlay();

	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		SAssignNew(Widget, SMageHud, this);
		Viewport->AddViewportWidgetContent(Widget.ToSharedRef());
	}
}

void AMageHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && Widget)
	{
		Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
	}
	Widget.Reset();

	Super::EndPlay(EndPlayReason);
}

void AMageHUD::TogglePanel(EMagePanel NewPanel)
{
	Panel = Panel == NewPanel ? EMagePanel::None : NewPanel;
}

void AMageHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMageCharacter* Player = Cast<AMageCharacter>(GetOwningPawn());

	// Everyone else has a bar above their head
	for (const AMageCharacterBase* Character : TActorRange<AMageCharacterBase>(GetWorld()))
	{
		const UMageAttributeSet* Attributes = Character->GetAttributes();
		if (Character == Player || !Character->IsAlive() || !Attributes || Attributes->GetMaxHealth() <= 0.0f)
		{
			continue;
		}

		const FVector Head = Character->GetActorLocation() + FVector(0.0f, 0.0f, Character->GetSimpleCollisionHalfHeight() + 30.0f);
		const FVector Screen = Project(Head);
		if (Screen.Z > 0.0f)
		{
			const bool bBurning = Character->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Burning);
			const bool bSlowed = Character->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Slowed);
			const FLinearColor Color = !Character->IsHostileTo(Player) ? FLinearColor::Green
				: bBurning ? FLinearColor(1.0f, 0.4f, 0.0f)
				: bSlowed ? FLinearColor(0.1f, 0.4f, 1.0f) : FLinearColor::Red;
			DrawBar(Screen.X - 30.0f, Screen.Y, 60.0f, 6.0f, Attributes->GetHealth() / Attributes->GetMaxHealth(), Color);
		}
	}

	if (!Player)
	{
		return;
	}

	DrawText(TEXT("Testing: keys 1 to 4 change to fire, water, earth or wind"), FLinearColor(0.8f, 0.8f, 0.8f), 20.0f, 16.0f);

	if (!Player->IsAlive())
	{
		DrawCentered(TEXT("You died"), FLinearColor::Red, 0.4f, 2.0f);
		return;
	}

	DrawLootNames();
	DrawNotices();
	DrawLevelUp(Player);
	DrawAltar(Player);
}

void AMageHUD::DrawCentered(const FString& Text, const FLinearColor& Color, float Y, float Scale)
{
	float Width, Height;
	GetTextSize(Text, Width, Height, nullptr, Scale);
	DrawText(Text, Color, (Canvas->ClipX - Width) * 0.5f, Canvas->ClipY * Y, nullptr, Scale);
}

void AMageHUD::ShowNotice(const FString& Text, const FLinearColor& Color)
{
	// Repeating it only keeps it on screen longer
	Notices.RemoveAll([&Text](const FNotice& Notice) { return Notice.Text == Text; });
	Notices.Add({ Text, Color, GetWorld()->GetTimeSeconds() });
}

void AMageHUD::DrawNotices()
{
	const double Now = GetWorld()->GetTimeSeconds();
	Notices.RemoveAll([Now](const FNotice& Notice) { return Now - Notice.Time > 4.0; });
	for (int32 Index = 0; Index < Notices.Num(); ++Index)
	{
		DrawCentered(Notices[Index].Text, Notices[Index].Color, 0.62f + 0.035f * Index, 1.2f);
	}
}

void AMageHUD::DrawLootNames()
{
	for (const AMageLoot* Loot : TActorRange<AMageLoot>(GetWorld()))
	{
		const FVector Screen = Project(Loot->GetActorLocation());
		if (Loot->IsForLocalPlayer() && Screen.Z > 0.0f)
		{
			const FString Name = MageItems::GetSlotName(Loot->GetItem().Slot);
			float Width, Height;
			GetTextSize(Name, Width, Height);
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Screen.X - Width * 0.5f - 4.0f, Screen.Y + 10.0f, Width + 8.0f, Height + 2.0f);
			DrawText(Name, MageItems::GetColor(Loot->GetItem().Rarity), Screen.X - Width * 0.5f, Screen.Y + 11.0f);
		}
	}
}

void AMageHUD::DrawLevelUp(const AMageCharacter* Player)
{
	const AMagePlayerState* State = Player->GetPlayerState<AMagePlayerState>();
	// The saved level arriving is not a level up
	if (!State || !State->IsRestored())
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (LastLevel > 0 && State->GetMageLevel() > LastLevel)
	{
		LevelUpTime = Now;
	}
	LastLevel = State->GetMageLevel();
	if (Now - LevelUpTime < 2.5)
	{
		DrawCentered(FString::Printf(TEXT("Level %d!"), LastLevel), FLinearColor::Yellow, 0.25f, 2.0f);
	}
}

void AMageHUD::DrawAltar(const AMageCharacter* Player)
{
	const AMageAltar* Altar = AMageAltar::FindNear(Player);
	if (!Altar)
	{
		return;
	}

	float Y = 0.14f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), Canvas->ClipX * 0.5f - 240.0f, Canvas->ClipY * (Y - 0.02f), 480.0f, Canvas->ClipY * 0.22f);
	DrawCentered(TEXT("Altar of the Elements"), FLinearColor(0.85f, 0.75f, 0.5f), Y, 1.5f);
	if (Player->GetMageClass() >= EMageClass::Ice)
	{
		DrawCentered(TEXT("Your elements are already combined"), FLinearColor::White, Y + 0.05f, 1.2f);
		return;
	}

	for (const FMageCombination& Combination : MageClasses::GetCombinations())
	{
		if (!Combination.Includes(Player->GetMageClass()))
		{
			continue;
		}

		const FString Text = FString::Printf(TEXT("%s + %s = %s"), *MageClasses::GetInfo(Combination.First).Name,
			*MageClasses::GetInfo(Combination.Second).Name, *Combination.Name);
		Y += 0.045f;
		if (!Combination.IsAvailable())
		{
			DrawCentered(Text + TEXT("   (coming soon)"), FLinearColor(0.7f, 0.7f, 0.7f), Y, 1.2f);
		}
		else if (Player->GetMageLevel() < Altar->RequiredLevel)
		{
			DrawCentered(FString::Printf(TEXT("%s   (level %d needed)"), *Text, Altar->RequiredLevel), FLinearColor(1.0f, 0.5f, 0.3f), Y, 1.2f);
		}
		else
		{
			DrawCentered(Text + TEXT("   -   press F"), FLinearColor::Yellow, Y, 1.2f);
		}
	}
}

void AMageHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X - 1.0f, Y - 1.0f, Width + 2.0f, Height + 2.0f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.0f, 1.0f), Height);
}
