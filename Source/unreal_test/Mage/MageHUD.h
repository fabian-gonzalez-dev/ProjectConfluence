#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MageHUD.generated.h"

class AMageCharacter;
class SMageHud;

/** Windows opened with the buttons on the bottom right. Only one at a time */
UENUM()
enum class EMagePanel : uint8
{
	None,
	Inventory,
	Skills,
	Character
};

/** Creates the screen interface, and draws by itself what is tied to the world or only appears for a moment */
UCLASS()
class AMageHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

	EMagePanel GetPanel() const { return Panel; }

	/** Line that appears for a few seconds, e.g. when finding something */
	void ShowNotice(const FString& Text, const FLinearColor& Color);

	/** Opens it, or closes it if it was already open. Also a console command */
	UFUNCTION(Exec)
	void TogglePanel(EMagePanel NewPanel);

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);
	void DrawCentered(const FString& Text, const FLinearColor& Color, float Y, float Scale);
	void DrawLevelUp(const AMageCharacter* Player);
	void DrawAltar(const AMageCharacter* Player);
	void DrawLootNames();
	void DrawNotices();

	struct FNotice
	{
		FString Text;
		FLinearColor Color;
		double Time;
	};
	TArray<FNotice> Notices;

	TSharedPtr<SMageHud> Widget;

	EMagePanel Panel = EMagePanel::None;

	/** Zero until the level is known, to notice when it goes up */
	int32 LastLevel = 0;

	double LevelUpTime = -100.0;
};
