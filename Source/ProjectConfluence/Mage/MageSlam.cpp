#include "MageSlam.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "Engine/World.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AMageSlam::AMageSlam()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = Delay + 0.3f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Area = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Area"));
	Area->SetupAttachment(RootComponent);
	Area->SetCastShadow(false);
	MageVisuals::SetShape(Area, TEXT("/Engine/BasicShapes/Cylinder"));

	Fill = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fill"));
	Fill->SetupAttachment(RootComponent);
	Fill->SetCastShadow(false);
	MageVisuals::SetShape(Fill, TEXT("/Engine/BasicShapes/Cylinder"));
}

void AMageSlam::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AMageSlam, Radius, COND_InitialOnly);
}

void AMageSlam::Mark(AMageCharacterBase* Caster, const FVector& Point, float Damage, float Radius)
{
	const FTransform Transform(Point);
	AMageSlam* Slam = Caster->GetWorld()->SpawnActorDeferred<AMageSlam>(StaticClass(), Transform, nullptr, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Slam->Damage = Damage;
	Slam->Radius = Radius;
	Slam->FinishSpawning(Transform);
}

void AMageSlam::BeginPlay()
{
	Super::BeginPlay();

	// The engine cylinder has a 50 unit radius and is 100 tall
	Area->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.03f));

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
