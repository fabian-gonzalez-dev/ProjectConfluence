#include "MageEarthAbilities.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "MageCharacterBase.h"
#include "MageQuake.h"
#include "MageTags.h"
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

UMageQuakeAbility::UMageQuakeAbility()
{
	Cooldown = 5.0f;
	Damage = 40.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Special);
}

void UMageQuakeAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	const FVector Feet = Caster->GetActorLocation() - FVector(0.0f, 0.0f, Caster->GetSimpleCollisionHalfHeight());
	const FTransform Transform(Feet);
	AMageQuake* Quake = GetWorld()->SpawnActorDeferred<AMageQuake>(AMageQuake::StaticClass(), Transform,
		Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Quake->Damage = Damage;
	Quake->FinishSpawning(Transform);
}
