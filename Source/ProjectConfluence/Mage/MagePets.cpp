#include "MagePets.h"
#include "MageCave.h"
#include "MageDesert.h"
#include "MageKingSlime.h"
#include "MageTundra.h"
#include "MageVolcano.h"

FString MagePets::GetName(EMagePetKind Kind)
{
	switch (Kind)
	{
	case EMagePetKind::LittleSlime: return TEXT("Little Slime");
	case EMagePetKind::KingSlime: return TEXT("Mini King Slime");
	case EMagePetKind::SpiderQueen: return TEXT("Mini Spider Queen");
	case EMagePetKind::EmperorScorpion: return TEXT("Mini Scorpion");
	case EMagePetKind::FrostGiant: return TEXT("Mini Frost Giant");
	case EMagePetKind::MagmaLord: return TEXT("Mini Magma Lord");
	default: return FString();
	}
}

FString MagePets::GetSource(EMagePetKind Kind)
{
	const TSubclassOf<AMageEnemy> Monster = GetMonster(Kind);
	const FString Boss = Monster ? Monster.GetDefaultObject()->GetBossName() : FString();
	return Boss.IsEmpty() ? FString(TEXT("Everyone has it")) : TEXT("Defeat the ") + Boss;
}

TSubclassOf<AMageEnemy> MagePets::GetMonster(EMagePetKind Kind)
{
	switch (Kind)
	{
	case EMagePetKind::LittleSlime: return AMageSmallSlime::StaticClass();
	case EMagePetKind::KingSlime: return AMageKingSlime::StaticClass();
	case EMagePetKind::SpiderQueen: return AMageSpiderQueen::StaticClass();
	case EMagePetKind::EmperorScorpion: return AMageEmperorScorpion::StaticClass();
	case EMagePetKind::FrostGiant: return AMageFrostGiant::StaticClass();
	case EMagePetKind::MagmaLord: return AMageMagmaLord::StaticClass();
	default: return nullptr;
	}
}
