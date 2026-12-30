#include "MageFireZone.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMageFireZone::AMageFireZone()
{
	bReplicates = true;
	InitialLifeSpan = 4.0f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCastShadow(false);
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cylinder"));

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
	Light->SetLightColor(FLinearColor(1.0f, 0.35f, 0.05f));
	Light->SetAttenuationRadius(600.0f);
	Light->SetCastShadows(false);
}

void AMageFireZone::BeginPlay()
{
	Super::BeginPlay();

	// The engine cylinder has a 50 unit radius
	Mesh->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.03f));
	MageVisuals::SetColor(Mesh, FLinearColor(1.0f, 0.12f, 0.0f));

	if (HasAuthority())
	{
		DamageEnemies(Damage * 0.5f);
		// The last one comes shortly before the zone disappears
		GetWorldTimerManager().SetTimer(BurnTimer, this, &AMageFireZone::Burn, InitialLifeSpan * 0.95f / BurnCount, true);
	}
}

void AMageFireZone::Burn()
{
	if (++BurnsDone >= BurnCount)
	{
		GetWorldTimerManager().ClearTimer(BurnTimer);
	}
	DamageEnemies(Damage * 0.5f / BurnCount);
}

void AMageFireZone::DamageEnemies(float Amount)
{
	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, Amount);
	}
}
