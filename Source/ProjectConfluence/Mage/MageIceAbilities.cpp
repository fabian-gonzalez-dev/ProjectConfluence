#include "MageIceAbilities.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageSpikes.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"
#include "MageVisuals.h"

AMageIceLance::AMageIceLance()
{
	Color = FLinearColor(0.35f, 0.8f, 1.0f);
	// The tip forward
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cone"));
	Mesh->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	Mesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 1.1f));
	Movement->InitialSpeed = 2600.0f;
	Movement->MaxSpeed = 2600.0f;
	// Same reach as the other projectiles
	InitialLifeSpan = 1.2f;
}

UMageIceLanceAbility::UMageIceLanceAbility()
{
	ProjectileClass = AMageIceLance::StaticClass();
}

void UMageFrostWaveAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageFrostWave>(Caster, GetLaunchTransform(Caster, AimPoint));
}

void UMageIceBurstAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageIceBurst>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageBlizzardAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageBlizzard>(Caster, FTransform(FindFloor(AimPoint)));
}
