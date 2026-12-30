#pragma once

#include "NativeGameplayTags.h"

namespace MageTags
{
	// Magnitudes passed to gameplay effects at runtime (SetByCaller)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Duration);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Mana);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_SpeedMultiplier);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Basic);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Strong);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Area);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Ultimate);

	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Burning);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Slowed);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
}
