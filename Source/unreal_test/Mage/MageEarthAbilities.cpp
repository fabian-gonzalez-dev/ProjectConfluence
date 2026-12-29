#include "MageEarthAbilities.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageSpikes.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"
#include "MageVisuals.h"

AMageRock::AMageRock()
{
	Color = FLinearColor(0.25f, 0.12f, 0.04f);
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cube"));
	Mesh->SetRelativeRotation(FRotator(35.0f, 0.0f, 45.0f));
	// Rocks do not glow
	Light->SetVisibility(false);
}

UMageRockAbility::UMageRockAbility()
{
	ProjectileClass = AMageRock::StaticClass();
}

void UMageBoulderAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageBoulder>(Caster, GetLaunchTransform(Caster, AimPoint));
}

UMageSpikesAbility::UMageSpikesAbility()
{
	Damage = 40.0f;
}

void UMageSpikesAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageSpikes>(Caster, GetFeetTransform(Caster));
}

void UMageEarthquakeAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageEarthquake>(Caster, GetFeetTransform(Caster));
}
