#include "MageWave.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageWave::AMageWave()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	// Together with the speed, a reach of about 900
	InitialLifeSpan = 0.8f;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(20.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	RootComponent = Collision;

	// A lying cylinder, half sunk in the floor
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -55.0f), FRotator(0.0f, 0.0f, 90.0f));
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cylinder"));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 1100.0f;
	Movement->MaxSpeed = 1100.0f;
	Movement->ProjectileGravityScale = 0.0f;
}

void AMageWave::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	Movement->OnProjectileStop.AddDynamic(this, &AMageWave::OnStopped);
}

void AMageWave::BeginPlay()
{
	Super::BeginPlay();

	// The engine cylinder has a 50 unit radius and is 100 tall
	Mesh->SetRelativeScale3D(FVector(HalfDepth / 50.0f, 2.0f, HalfWidth / 50.0f));
	MageVisuals::SetColor(Mesh, FLinearColor(0.02f, 0.25f, 1.0f));
}

void AMageWave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	if (!HasAuthority() || !Caster)
	{
		return;
	}

	// What it advanced this frame also counts, so that nobody is skipped at a low frame rate
	const float Step = Movement->Velocity.Size() * DeltaSeconds;
	for (AMageCharacterBase* Enemy : TActorRange<AMageCharacterBase>(GetWorld()))
	{
		const FVector Offset = GetActorTransform().InverseTransformPositionNoScale(Enemy->GetActorLocation());
		const float EnemyRadius = Enemy->GetSimpleCollisionRadius();
		if (!Enemy->IsAlive() || !Caster->IsHostileTo(Enemy) || AlreadyHit.Contains(Enemy)
			|| Offset.X > HalfDepth + EnemyRadius || Offset.X < -HalfDepth - EnemyRadius - Step
			|| FMath::Abs(Offset.Y) > HalfWidth + EnemyRadius || FMath::Abs(Offset.Z) > 200.0f)
		{
			continue;
		}

		AlreadyHit.Add(Enemy);
		MageCombat::ApplyDamage(Caster, Enemy, Damage);
		MageCombat::Push(Enemy, GetActorForwardVector() * PushSpeed + FVector(0.0f, 0.0f, PushLift));
	}
}

void AMageWave::OnStopped(const FHitResult& Hit)
{
	if (HasAuthority())
	{
		Destroy();
	}
}
