#include "MageClasses.h"
#include "MageEarthAbilities.h"
#include "MageFireAbilities.h"
#include "MageWaterAbilities.h"
#include "MageWindAbilities.h"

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
			{ TEXT("Boulder"), UMageBoulderAbility::StaticClass() },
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
	case EMageClass::Fire:
	default:
		return { TEXT("Fire"), FLinearColor(1.0f, 0.35f, 0.0f),
		{
			{ TEXT("Fireball"), UMageFireballAbility::StaticClass() },
			{ TEXT("Great Fireball"), UMageBigFireballAbility::StaticClass() },
			{ TEXT("Explosion"), UMageFireExplosionAbility::StaticClass() },
			{ TEXT("Meteor Shower"), UMageMeteorShowerAbility::StaticClass() }
		} };
	}
}
