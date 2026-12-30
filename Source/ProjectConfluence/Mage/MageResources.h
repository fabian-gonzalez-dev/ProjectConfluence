#pragma once

#include "CoreMinimal.h"
#include "MageTrades.h"
#include "MageResources.generated.h"

/** What is gathered in the hunting zones and, in the same order, what each one becomes in the city.
 *  New ones go at the end, since they are saved by their number */
UENUM()
enum class EMageResource : uint8
{
	Ore,
	Wood,
	Fiber,
	Hide,

	Ingot,
	Planks,
	Cloth,
	Leather,

	Count UMETA(Hidden)
};

namespace MageResources
{
	constexpr int32 KindCount = static_cast<int32>(EMageResource::Count);
	constexpr int32 RawCount = 4;

	/** How many fit in one space of the bag */
	constexpr int32 StackSize = 50;

	/** In gold, of each one of tier 1 */
	constexpr int32 RawPrice = 1;
	constexpr int32 RefinedPrice = 4;

	FString GetName(EMageResource Resource);
	FLinearColor GetColor(EMageResource Resource);

	inline bool IsRaw(EMageResource Resource) { return static_cast<int32>(Resource) < RawCount; }

	/** The skill it is obtained with: gathering for the raw ones, and refining for the others */
	EMageTrade GetTrade(EMageResource Resource);

	/** What a refining skill makes, and from what */
	EMageResource GetRefined(EMageTrade Refining);
	EMageResource GetRaw(EMageTrade Refining);

	// Gathering
	constexpr int32 GatheredAmount = 2;
	constexpr int32 GatheringExperience = 15;
	/** In seconds. A tenth less per level */
	inline float GetGatheringTime(int32 Level) { return 3.0f - 0.1f * (Level - 1); }
	/** Of getting one more, from 0 to 1. Five more points per level */
	inline float GetExtraChance(int32 Level) { return 0.05f * (Level - 1); }

	// Refining
	/** Raw ones spent in each try, whether it works or not */
	constexpr int32 RawPerTry = 2;
	constexpr int32 RefiningExperience = 10;
	/** From 0 to 1. Two more points per level */
	inline float GetRefiningChance(int32 Level) { return FMath::Min(0.6f + 0.02f * (Level - 1), 1.0f); }
}
