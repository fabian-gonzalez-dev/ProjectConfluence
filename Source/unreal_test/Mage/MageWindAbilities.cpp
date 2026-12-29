#include "MageWindAbilities.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"
#include "MageTornado.h"

AMageWindBlade::AMageWindBlade()
{
	Color = FLinearColor(0.55f, 1.0f, 0.8f);
	Mesh->SetRelativeScale3D(FVector(0.35f, 0.9f, 0.08f));
	Movement->InitialSpeed = 2600.0f;
	Movement->MaxSpeed = 2600.0f;
	// Same reach as the other projectiles
	InitialLifeSpan = 1.2f;
}

UMageWindBladeAbility::UMageWindBladeAbility()
{
	ProjectileClass = AMageWindBlade::StaticClass();
}

void UMageGustAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	const FRotator Direction = GetLaunchTransform(Caster, AimPoint).Rotator();
	SpawnEffect<AMageGust>(Caster, FTransform(Direction, Caster->GetActorLocation()));
}

UMageTornadoAbility::UMageTornadoAbility()
{
	Damage = 30.0f;
}

void UMageTornadoAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageTornado>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageHurricaneAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageHurricane>(Caster, GetFeetTransform(Caster));
}
