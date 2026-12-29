#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "Templates/SubclassOf.h"
#include "MageClasses.generated.h"

/** Magic class of a player. Changing it replaces all the abilities */
UENUM()
enum class EMageClass : uint8
{
	Fire,
	Water,
	Earth,
	Wind
};

struct FMageSlotInfo
{
	FString Name;
	/** Null if the class has nothing there yet */
	TSubclassOf<UMageAbility> Ability;
};

struct FMageClassInfo
{
	FString Name;
	FLinearColor Color;
	/** Indexed by EMageAbilitySlot */
	FMageSlotInfo Slots[static_cast<int32>(EMageAbilitySlot::Count)];
};

namespace MageClasses
{
	FMageClassInfo GetInfo(EMageClass Class);
}
