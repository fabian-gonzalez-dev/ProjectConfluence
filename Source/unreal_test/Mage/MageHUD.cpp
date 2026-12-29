#include "MageHUD.h"
#include "AbilitySystemComponent.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageTags.h"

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

	const float Bottom = Canvas->ClipY - 60.0f;
	if (!Player->IsAlive())
	{
		DrawText(TEXT("Has muerto"), FLinearColor::Red, Canvas->ClipX * 0.5f - 80.0f, Canvas->ClipY * 0.4f, nullptr, 2.0f);
		return;
	}

	const UMageAttributeSet* Attributes = Player->GetAttributes();
	if (Attributes->GetMaxHealth() > 0.0f)
	{
		DrawBar(40.0f, Bottom, 300.0f, 24.0f, Attributes->GetHealth() / Attributes->GetMaxHealth(), FLinearColor(0.7f, 0.0f, 0.0f));
		DrawText(FString::Printf(TEXT("%.0f / %.0f"), Attributes->GetHealth(), Attributes->GetMaxHealth()), FLinearColor::White, 150.0f, Bottom + 3.0f);
	}
	const FMageClassInfo Class = MageClasses::GetInfo(Player->GetMageClass());
	const TCHAR* Keys[] = { TEXT("Izq."), TEXT("Der."), TEXT("Q"), TEXT("E") };
	for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(Keys); ++Slot)
	{
		DrawSlot(Player, static_cast<EMageAbilitySlot>(Slot), FString::Printf(TEXT("%s %s"), Keys[Slot], *Class.Slots[Slot].Name),
			Class.Slots[Slot].Ability ? Class.Color : FLinearColor(0.1f, 0.1f, 0.1f), 40.0f + Slot * 170.0f, Bottom - 36.0f);
	}
	DrawText(FString::Printf(TEXT("%s   (1 Fuego, 2 Agua, 3 Tierra, 4 Viento)"), *Class.Name), FLinearColor::White, 40.0f, Bottom - 62.0f);
}

void AMageHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X - 1.0f, Y - 1.0f, Width + 2.0f, Height + 2.0f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.0f, 1.0f), Height);
}

void AMageHUD::DrawSlot(const AMageCharacter* Player, EMageAbilitySlot Slot, const FString& Label, const FLinearColor& Color, float X, float Y)
{
	float Duration = 0.0f;
	const float Remaining = Player->GetSlotCooldown(Slot, Duration);
	const float Ready = Duration > 0.0f ? 1.0f - Remaining / Duration : 1.0f;

	DrawBar(X, Y, 160.0f, 24.0f, Ready, Ready >= 1.0f ? Color : Color * 0.3f);
	DrawText(Remaining >= 1.0f ? FString::Printf(TEXT("%s  %.0f"), *Label, Remaining) : Label, FLinearColor::White, X + 8.0f, Y + 3.0f);
}
