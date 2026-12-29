#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "MageClasses.generated.h"

class UMageAbility;

/** Magic class of a player. Changing it replaces both abilities */
UENUM()
enum class EMageClass : uint8
{
	Fire,
	Water,
	Earth,
	Wind
};

struct FMageClassInfo
{
	FString Name;
	FLinearColor Color;
	TSubclassOf<UMageAbility> Basic;
	TSubclassOf<UMageAbility> Special;
};

namespace MageClasses
{
	FMageClassInfo GetInfo(EMageClass Class);
}
