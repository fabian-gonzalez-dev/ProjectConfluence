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
		for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(GetInstigator<AMageCharacterBase>(), GetActorLocation(), Radius))
		{
			MageCombat::ApplyDamage(GetInstigator<AMageCharacterBase>(), Enemy, ExplosionDamage);
		}

		BurnEnemies();
		GetWorldTimerManager().SetTimer(BurnTimer, this, &AMageFireZone::BurnEnemies, 0.5f, true);
	}
}

void AMageFireZone::BurnEnemies()
{
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(GetInstigator<AMageCharacterBase>(), GetActorLocation(), Radius))
	{
		MageCombat::ApplyBurn(GetInstigator<AMageCharacterBase>(), Enemy, BurnDamagePerSecond, BurnDuration);
	}
}
