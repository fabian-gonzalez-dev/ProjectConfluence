#pragma once

#include "CoreMinimal.h"
#include "MagePets.generated.h"

class AMageEnemy;

/** Companions that a player can have. New ones go at the end, since they are saved by their number */
UENUM()
enum class EMagePetKind : uint8
{
	/** The one every player starts with */
	LittleSlime,
	/** Each of the others comes from the boss of a hunting zone */
	KingSlime,
	SpiderQueen,
	EmperorScorpion,
	FrostGiant,
	MagmaLord,

	Count UMETA(Hidden)
};

namespace MagePets
{
	constexpr int32 KindCount = static_cast<int32>(EMagePetKind::Count);

	FString GetName(EMagePetKind Kind);

	/** How to get it, e.g. "Defeat the King Slime" */
	FString GetSource(EMagePetKind Kind);

	/** The pet is a miniature of this monster */
	TSubclassOf<AMageEnemy> GetMonster(EMagePetKind Kind);
}
