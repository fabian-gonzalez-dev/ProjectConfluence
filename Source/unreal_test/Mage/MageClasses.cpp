#include "MageClasses.h"
#include "MageFireAbilities.h"
#include "MageWaterAbilities.h"

FMageClassInfo MageClasses::GetInfo(EMageClass Class)
{
	switch (Class)
	{
	case EMageClass::Water:
		return { TEXT("Agua"), FLinearColor(0.05f, 0.35f, 1.0f), UMageWaterJetAbility::StaticClass(), UMageWaveAbility::StaticClass() };
	case EMageClass::Fire:
	default:
		return { TEXT("Fuego"), FLinearColor(1.0f, 0.35f, 0.0f), UMageFireballAbility::StaticClass(), UMageFireExplosionAbility::StaticClass() };
	}
}
