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
	Wind,
	/** Water and wind */
	Ice,

	Count UMETA(Hidden)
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

/** Two basic elements and the class they become */
struct FMageCombination
{
	EMageClass First;
	EMageClass Second;
	FString Name;
	/** Count while the class does not exist yet */
	EMageClass Result = EMageClass::Count;

	bool Includes(EMageClass Class) const { return First == Class || Second == Class; }
	bool IsAvailable() const { return Result != EMageClass::Count; }
};

namespace MageClasses
{
	const TArray<FMageCombination>& GetCombinations();
	FMageClassInfo GetInfo(EMageClass Class);
}
