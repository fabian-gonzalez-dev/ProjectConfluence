#include "MageSlam.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMageSlam::AMageSlam()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = Delay + 0.3f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// The engine cylinder has a 50 unit radius and is 100 tall
	Area = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Area"));
	Area->SetupAttachment(RootComponent);
	Area->SetCastShadow(false);
	Area->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.03f));
	MageVisuals::SetShape(Area, TEXT("/Engine/BasicShapes/Cylinder"));

	Fill = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fill"));
	Fill->SetupAttachment(RootComponent);
	Fill->SetCastShadow(false);
	MageVisuals::SetShape(Fill, TEXT("/Engine/BasicShapes/Cylinder"));
}

void AMageSlam::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Area, FLinearColor(0.35f, 0.02f, 0.02f));
	MageVisuals::SetColor(Fill, FLinearColor(1.0f, 0.05f, 0.02f));

	if (HasAuthority())
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AMageSlam::Land, Delay, false);
	}
}

void AMageSlam::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Spread = Radius / 50.0f * FMath::Clamp(GetGameTimeSinceCreation() / Delay, 0.02f, 1.0f);
	Fill->SetRelativeScale3D(FVector(Spread, Spread, 0.04f));
}

void AMageSlam::Land()
{
	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, Damage);
		MageCombat::Push(Enemy, (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 600.0f + FVector(0.0f, 0.0f, 250.0f));
	}
}
