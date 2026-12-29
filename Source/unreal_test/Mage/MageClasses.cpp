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
		return { TEXT("Agua"), FLinearColor(0.05f, 0.35f, 1.0f),
		{
			{ TEXT("Bola de agua"), UMageWaterBallAbility::StaticClass() },
			{ TEXT("Ola"), UMageWaveAbility::StaticClass() },
			{ TEXT("G\u00E9iser"), UMageGeyserAbility::StaticClass() },
			{ TEXT("Diluvio"), UMageDelugeAbility::StaticClass() }
		} };
	case EMageClass::Earth:
		return { TEXT("Tierra"), FLinearColor(0.45f, 0.22f, 0.07f),
		{
			{ TEXT("Roca"), UMageRockAbility::StaticClass() },
			{ TEXT("Pe\u00F1asco"), UMageBoulderAbility::StaticClass() },
			{ TEXT("Picos"), UMageSpikesAbility::StaticClass() },
			{ TEXT("Terremoto"), UMageEarthquakeAbility::StaticClass() }
		} };
	case EMageClass::Wind:
		return { TEXT("Viento"), FLinearColor(0.2f, 0.65f, 0.45f),
		{
			{ TEXT("Cuchilla"), UMageWindBladeAbility::StaticClass() },
			{ TEXT("R\u00E1faga"), UMageGustAbility::StaticClass() },
			{ TEXT("Tornado"), UMageTornadoAbility::StaticClass() },
			{ TEXT("Hurac\u00E1n"), UMageHurricaneAbility::StaticClass() }
		} };
	case EMageClass::Fire:
	default:
		return { TEXT("Fuego"), FLinearColor(1.0f, 0.35f, 0.0f),
		{
			{ TEXT("Bola de fuego"), UMageFireballAbility::StaticClass() },
			{ TEXT("Gran bola"), UMageBigFireballAbility::StaticClass() },
			{ TEXT("Explosi\u00F3n"), UMageFireExplosionAbility::StaticClass() },
			{ TEXT("Meteoros"), UMageMeteorShowerAbility::StaticClass() }
		} };
	}
}
