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
		return { TEXT("Agua"), FLinearColor(0.05f, 0.35f, 1.0f), UMageWaterJetAbility::StaticClass(), UMageWaveAbility::StaticClass() };
	case EMageClass::Earth:
		return { TEXT("Tierra"), FLinearColor(0.45f, 0.22f, 0.07f), UMageRockAbility::StaticClass(), UMageQuakeAbility::StaticClass() };
	case EMageClass::Wind:
		return { TEXT("Viento"), FLinearColor(0.2f, 0.65f, 0.45f), UMageWindBladeAbility::StaticClass(), UMageTornadoAbility::StaticClass() };
	case EMageClass::Fire:
	default:
		return { TEXT("Fuego"), FLinearColor(1.0f, 0.35f, 0.0f), UMageFireballAbility::StaticClass(), UMageFireExplosionAbility::StaticClass() };
	}
}
