#pragma once

#include "CoreMinimal.h"
#include "MageTrades.generated.h"

/** Secondary skills, which go up by practicing them and not by killing. New ones go at the end, since they are saved in this order */
UENUM()
enum class EMageTrade : uint8
{
	Crafting,
	Cooking,

	// Gathering, in the hunting zones
	Mining,
	Logging,
	Harvesting,
	Skinning,

	// Refining what was gathered, in the city
	Smelting,
	Woodworking,
	Weaving,
	Leatherworking,

	Count UMETA(Hidden)
};

namespace MageTrades
{
	inline FString GetName(EMageTrade Trade)
	{
		const TCHAR* Names[] = { TEXT("Crafting"), TEXT("Cooking"), TEXT("Mining"), TEXT("Logging"), TEXT("Harvesting"), TEXT("Skinning"),
			TEXT("Smelting"), TEXT("Woodworking"), TEXT("Weaving"), TEXT("Leatherworking") };
		static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EMageTrade::Count));
		return Names[static_cast<int32>(Trade)];
	}
}

/** Progress of a player in one of them */
USTRUCT()
struct FMageTradeProgress
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Level = 1;

	/** Within the current level */
	UPROPERTY()
	int32 Experience = 0;

	static constexpr int32 MaxLevel = 20;

	static int32 GetExperienceToNextLevel(int32 Level) { return 50 * Level; }

	void Add(int32 Amount)
	{
		Experience += Amount;
		while (Level < MaxLevel && Experience >= GetExperienceToNextLevel(Level))
		{
			Experience -= GetExperienceToNextLevel(Level);
			++Level;
		}
		if (Level >= MaxLevel)
		{
			Experience = 0;
		}
	}

	bool operator==(const FMageTradeProgress& Other) const { return Level == Other.Level && Experience == Other.Experience; }
};
