#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MageHUD.generated.h"

class AMageCharacter;
enum class EMageAbilitySlot : uint8;

/** Placeholder HUD: health bars and cooldowns */
UCLASS()
class AMageHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

private:

	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);
	void DrawSlot(const AMageCharacter* Player, EMageAbilitySlot Slot, const FString& Label, const FLinearColor& Color, float X, float Y);
};
