#include "MagePets.h"
#include "MageKingSlime.h"

FString MagePets::GetName(EMagePetKind Kind)
{
	switch (Kind)
	{
	case EMagePetKind::LittleSlime: return TEXT("Little Slime");
	case EMagePetKind::KingSlime: return TEXT("Mini King Slime");
	default: return FString();
	}
}

FString MagePets::GetSource(EMagePetKind Kind)
{
	return Kind == EMagePetKind::KingSlime ? TEXT("Defeat the King Slime") : TEXT("Everyone has it");
}

TSubclassOf<AMageEnemy> MagePets::GetMonster(EMagePetKind Kind)
{
	switch (Kind)
	{
	case EMagePetKind::LittleSlime: return AMageSmallSlime::StaticClass();
	case EMagePetKind::KingSlime: return AMageKingSlime::StaticClass();
	default: return nullptr;
	}
}
