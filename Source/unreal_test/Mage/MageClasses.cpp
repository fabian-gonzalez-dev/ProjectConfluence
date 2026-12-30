#include "MageClasses.h"
#include "MageEarthAbilities.h"
#include "MageFireAbilities.h"
#include "MageIceAbilities.h"
#include "MageWaterAbilities.h"
#include "MageWindAbilities.h"

const TArray<FMageCombination>& MageClasses::GetCombinations()
{
	static const TArray<FMageCombination> Combinations = {
		{ EMageClass::Water, EMageClass::Wind, TEXT("Ice"), EMageClass::Ice },
		{ EMageClass::Fire, EMageClass::Earth, TEXT("Lava") },
		{ EMageClass::Fire, EMageClass::Water, TEXT("Steam") },
		{ EMageClass::Fire, EMageClass::Wind, TEXT("Lightning") },
		{ EMageClass::Earth, EMageClass::Water, TEXT("Wood") },
		{ EMageClass::Earth, EMageClass::Wind, TEXT("Sand") },
	};
	return Combinations;
}

FMageClassInfo MageClasses::GetInfo(EMageClass Class)
{
	switch (Class)
	{
	case EMageClass::Water:
		return { TEXT("Water"), FLinearColor(0.05f, 0.35f, 1.0f),
		{
			{ TEXT("Water Ball"), UMageWaterBallAbility::StaticClass() },
			{ TEXT("Wave"), UMageWaveAbility::StaticClass() },
			{ TEXT("Geyser"), UMageGeyserAbility::StaticClass() },
			{ TEXT("Deluge"), UMageDelugeAbility::StaticClass() }
		} };
	case EMageClass::Earth:
		return { TEXT("Earth"), FLinearColor(0.45f, 0.22f, 0.07f),
		{
			{ TEXT("Rock"), UMageRockAbility::StaticClass() },
			{ TEXT("Boulders"), UMageBoulderAbility::StaticClass() },
			{ TEXT("Spikes"), UMageSpikesAbility::StaticClass() },
			{ TEXT("Earthquake"), UMageEarthquakeAbility::StaticClass() }
		} };
	case EMageClass::Wind:
		return { TEXT("Wind"), FLinearColor(0.2f, 0.65f, 0.45f),
		{
			{ TEXT("Wind Blade"), UMageWindBladeAbility::StaticClass() },
			{ TEXT("Gust"), UMageGustAbility::StaticClass() },
			{ TEXT("Tornado"), UMageTornadoAbility::StaticClass() },
			{ TEXT("Hurricane"), UMageHurricaneAbility::StaticClass() }
		} };
	case EMageClass::Ice:
		return { TEXT("Ice"), FLinearColor(0.35f, 0.75f, 0.95f),
		{
			{ TEXT("Ice Lance"), UMageIceLanceAbility::StaticClass() },
			{ TEXT("Frost Wave"), UMageFrostWaveAbility::StaticClass() },
			{ TEXT("Ice Burst"), UMageIceBurstAbility::StaticClass() },
			{ TEXT("Blizzard"), UMageBlizzardAbility::StaticClass() }
		} };
	case EMageClass::Fire:
	default:
		return { TEXT("Fire"), FLinearColor(1.0f, 0.35f, 0.0f),
		{
			{ TEXT("Fireball"), UMageFireballAbility::StaticClass() },
			{ TEXT("Flame Wave"), UMageFlameWaveAbility::StaticClass() },
			{ TEXT("Explosion"), UMageFireExplosionAbility::StaticClass() },
			{ TEXT("Meteor Shower"), UMageMeteorShowerAbility::StaticClass() }
		} };
	}
}
