#include "MageResources.h"

namespace
{
	struct FResourceInfo
	{
		const TCHAR* Name;
		FLinearColor Color;
		EMageTrade Trade;
	};

	// In the order of EMageResource
	const FResourceInfo Resources[] = {
		{ TEXT("Ore"), FLinearColor(0.9f, 0.4f, 0.15f), EMageTrade::Mining },
		{ TEXT("Wood"), FLinearColor(0.6f, 0.33f, 0.12f), EMageTrade::Logging },
		{ TEXT("Fiber"), FLinearColor(0.45f, 0.8f, 0.25f), EMageTrade::Harvesting },
		{ TEXT("Hide"), FLinearColor(0.75f, 0.5f, 0.35f), EMageTrade::Skinning },
		{ TEXT("Ingot"), FLinearColor(1.0f, 0.55f, 0.25f), EMageTrade::Smelting },
		{ TEXT("Planks"), FLinearColor(0.85f, 0.55f, 0.25f), EMageTrade::Woodworking },
		{ TEXT("Cloth"), FLinearColor(0.75f, 0.85f, 0.95f), EMageTrade::Weaving },
		{ TEXT("Leather"), FLinearColor(0.7f, 0.35f, 0.15f), EMageTrade::Leatherworking },
	};
	static_assert(UE_ARRAY_COUNT(Resources) == MageResources::KindCount);
}

FString MageResources::GetName(EMageResource Resource)
{
	return Resources[static_cast<int32>(Resource)].Name;
}

FLinearColor MageResources::GetColor(EMageResource Resource)
{
	return Resources[static_cast<int32>(Resource)].Color;
}

EMageTrade MageResources::GetTrade(EMageResource Resource)
{
	return Resources[static_cast<int32>(Resource)].Trade;
}

EMageResource MageResources::GetRefined(EMageTrade Refining)
{
	for (int32 Index = RawCount; Index < KindCount; ++Index)
	{
		if (Resources[Index].Trade == Refining)
		{
			return static_cast<EMageResource>(Index);
		}
	}
	return EMageResource::Count;
}

EMageResource MageResources::GetRaw(EMageTrade Refining)
{
	const EMageResource Refined = GetRefined(Refining);
	return Refined == EMageResource::Count ? Refined : static_cast<EMageResource>(static_cast<int32>(Refined) - RawCount);
}
