#include "MageWindAbilities.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageTags.h"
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

UMageTornadoAbility::UMageTornadoAbility()
{
	Cooldown = 5.0f;
	Damage = 30.0f;
	MaxRange = 1000.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Special);
}

void UMageTornadoAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	const FTransform Transform(FindFloor(AimPoint));
	AMageTornado* Tornado = GetWorld()->SpawnActorDeferred<AMageTornado>(AMageTornado::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Tornado->TotalDamage = Damage;
	Tornado->FinishSpawning(Transform);
}
