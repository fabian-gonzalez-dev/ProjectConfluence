#pragma once

#include "CoreMinimal.h"
#include "MageFood.generated.h"

/** Ingredients and dishes. Kept as amounts, so they take no room in the bag. New ones go at the end, since they are saved in this order */
UENUM()
enum class EMageFood : uint8
{
	RawChicken,
	RawMeat,
	RoastChicken,
	GrilledMeat,

	Count UMETA(Hidden)
};

namespace MageFood
{
	constexpr int32 KindCount = static_cast<int32>(EMageFood::Count);
	constexpr int32 MaxAmount = 99;

	/** Of its only ingredient, for one dish */
	constexpr int32 IngredientsPerDish = 2;
	constexpr int32 CookingExperience = 15;

	/** Every dish does the same: part of the maximum life, little by little. One more point per cooking level */
	inline float GetHealedLife(int32 CookingLevel) { return 0.3f + 0.01f * (CookingLevel - 1); }
	constexpr float HealingTime = 5.0f;
	constexpr float MealCooldown = 30.0f;

	/** In gold, of any dish at the shop */
	constexpr int32 DishPrice = 20;

	const EMageFood Dishes[] = { EMageFood::RoastChicken, EMageFood::GrilledMeat };

	inline FString GetName(EMageFood Food)
	{
		const TCHAR* Names[] = { TEXT("Raw Chicken"), TEXT("Raw Meat"), TEXT("Roast Chicken"), TEXT("Grilled Meat") };
		static_assert(UE_ARRAY_COUNT(Names) == KindCount);
		return Names[static_cast<int32>(Food)];
	}

	inline FLinearColor GetColor() { return FLinearColor(1.0f, 0.55f, 0.4f); }

	/** Count if it is not a dish */
	inline EMageFood GetIngredient(EMageFood Dish)
	{
		return Dish == EMageFood::RoastChicken ? EMageFood::RawChicken : Dish == EMageFood::GrilledMeat ? EMageFood::RawMeat : EMageFood::Count;
	}
}
