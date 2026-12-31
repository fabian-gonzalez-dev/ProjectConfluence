#include "MageProjectile.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageProjectile::AMageProjectile()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	InitialLifeSpan = 2.0f;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(20.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetRelativeScale3D(FVector(0.4f));
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Sphere"));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Collision);
	Light->SetAttenuationRadius(400.0f);
	Light->SetCastShadows(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 1600.0f;
	Movement->MaxSpeed = 1600.0f;
	Movement->ProjectileGravityScale = 0.0f;
}

void AMageProjectile::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	Collision->OnComponentBeginOverlap.AddDynamic(this, &AMageProjectile::OnOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AMageProjectile::OnStopped);
}

void AMageProjectile::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Mesh, Color);
	Light->SetLightColor(Color);
}

void AMageProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Not when it ends without hitting anything
	if (Remains && EndPlayReason == EEndPlayReason::Destroyed && GetLifeSpan() > 0.0f && !IsNetMode(NM_DedicatedServer))
	{
		GetWorld()->SpawnActor<AActor>(Remains, GetActorLocation(), GetActorRotation());
	}

	Super::EndPlay(EndPlayReason);
}

void AMageProjectile::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AMageCharacterBase* Target = Cast<AMageCharacterBase>(OtherActor);
	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	if (!HasAuthority() || bSpent || !Caster || !Caster->IsHostileTo(Target) || !Target->IsAlive())
	{
		return;
	}

	bSpent = true;
	HitEnemy(Caster, Target);
	Destroy();
}

void AMageProjectile::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	MageCombat::ApplyDamage(Caster, Enemy, Damage);
}

void AMageProjectile::OnStopped(const FHitResult& Hit)
{
	if (HasAuthority() && !bSpent)
	{
		bSpent = true;
		Destroy();
	}
}
