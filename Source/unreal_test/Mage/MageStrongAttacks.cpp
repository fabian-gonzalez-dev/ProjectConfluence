#include "MageStrongAttacks.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageBigFireball::AMageBigFireball()
{
	Mesh->SetRelativeScale3D(FVector(0.9f));
	Light->SetAttenuationRadius(700.0f);
	Movement->InitialSpeed = 1300.0f;
	Movement->MaxSpeed = 1300.0f;
}

void AMageBigFireball::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Explode();
}

void AMageBigFireball::HitWall()
{
	Explode();
}

void AMageBigFireball::Explode()
{
	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), ExplosionRadius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, Damage);
		MageCombat::Knockback(Enemy, Enemy->GetActorLocation() - GetActorLocation());
	}
}

AMageBoulder::AMageBoulder()
{
	PrimaryActorTick.bCanEverTick = true;

	bPiercing = true;
	Color = FLinearColor(0.25f, 0.12f, 0.04f);
	// Almost touches the floor from the height at which projectiles are launched
	Collision->InitSphereRadius(48.0f);
	Mesh->SetRelativeScale3D(FVector(1.0f, 0.95f, 0.9f));
	Light->SetVisibility(false);
	Movement->InitialSpeed = 1000.0f;
	Movement->MaxSpeed = 1000.0f;
	InitialLifeSpan = 1.0f;
}

void AMageBoulder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Mesh->AddLocalRotation(FRotator(-900.0f * DeltaSeconds, 0.0f, 0.0f));
}

void AMageBoulder::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	if (!AlreadyHit.Contains(Enemy))
	{
		AlreadyHit.Add(Enemy);
		MageCombat::ApplyDamage(Caster, Enemy, Damage);
		MageCombat::Knockback(Enemy, GetActorForwardVector());
	}
}

AMageGust::AMageGust()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = 0.35f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	for (int32 Index = 0; Index < 9; ++Index)
	{
		UStaticMeshComponent* Streak = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Streak%d"), Index));
		Streak->SetupAttachment(RootComponent);
		Streak->SetRelativeScale3D(FVector(0.12f, 0.9f, 0.3f));
		Streak->SetCastShadow(false);
		MageVisuals::SetShape(Streak, TEXT("/Engine/BasicShapes/Cube"));
		Streaks.Add(Streak);
	}
}

void AMageGust::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Streak : Streaks)
	{
		MageVisuals::SetColor(Streak, FLinearColor(0.55f, 1.0f, 0.8f));
	}

	if (!HasAuthority())
	{
		return;
	}

	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Range))
	{
		const FVector Direction = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if ((Direction | GetActorForwardVector()) >= FMath::Cos(FMath::DegreesToRadians(HalfAngle)))
		{
			MageCombat::ApplyDamage(Caster, Enemy, Damage);
			MageCombat::Knockback(Enemy, Direction);
		}
	}
}

void AMageGust::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Progress = FMath::Clamp(GetGameTimeSinceCreation() / InitialLifeSpan, 0.0f, 1.0f);
	for (int32 Index = 0; Index < Streaks.Num(); ++Index)
	{
		const FRotator Rotation(0.0f, HalfAngle * (Index * 2.0f / (Streaks.Num() - 1) - 1.0f), 0.0f);
		Streaks[Index]->SetRelativeLocationAndRotation(Rotation.Vector() * (80.0f + (Range - 80.0f) * Progress), Rotation);
	}
}
