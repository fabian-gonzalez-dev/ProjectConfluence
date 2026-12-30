#include "MageGoblin.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacter.h"
#include "MageVisuals.h"

AMageGoblinStone::AMageGoblinStone()
{
	// Red, to tell it apart from the spells of the players
	Color = FLinearColor(0.8f, 0.02f, 0.05f);
	Mesh->SetRelativeScale3D(FVector(0.3f));
	Light->SetAttenuationRadius(200.0f);
	Movement->InitialSpeed = 800.0f;
	Movement->MaxSpeed = 800.0f;
	InitialLifeSpan = 1.5f;
}

AMageGoblin::AMageGoblin()
{
	InitialHealth = 40.0f;
	InitialMoveSpeed = 260.0f;
	AttackDamage = 10.0f;
	AttackInterval = 2.0f;
	ExperienceReward = 12;
	Color = FLinearColor(0.35f, 0.3f, 0.05f);

	GetCapsuleComponent()->InitCapsuleSize(35.0f, 60.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -20.0f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.8f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Cone"));

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(GetMesh());
	Head->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	Head->SetRelativeScale3D(FVector(0.45f));
	MageVisuals::SetShape(Head, TEXT("/Engine/BasicShapes/Sphere"));
}

void AMageGoblin::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Head, FLinearColor(0.3f, 0.5f, 0.05f));
	// Nobody gets shot the moment it appears
	NextAttackTime = GetWorld()->GetTimeSeconds() + 1.0;
}

void AMageGoblin::UpdateBehavior(AMageCharacter* Target)
{
	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	const FVector Direction = Offset.GetSafeNormal2D();
	const float Distance = Offset.Size2D();
	const bool bCanSee = CanSee(Target);

	if (Distance < MinDistance)
	{
		AddMovementInput(-Direction);
	}
	else if (Distance > MaxDistance || !bCanSee)
	{
		AddMovementInput(Direction);
	}
	else
	{
		SetActorRotation(Direction.Rotation());
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (bCanSee && Distance <= MaxDistance && Now >= NextAttackTime)
	{
		NextAttackTime = Now + AttackInterval;
		ThrowStone(Direction);
	}
}

bool AMageGoblin::CanSee(const AMageCharacter* Target) const
{
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByObjectType(Hit, GetActorLocation(), Target->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic));
}

void AMageGoblin::ThrowStone(const FVector& Direction)
{
	const FTransform Transform(Direction.Rotation(), GetActorLocation() + Direction * 50.0f);
	AMageGoblinStone* Stone = GetWorld()->SpawnActorDeferred<AMageGoblinStone>(AMageGoblinStone::StaticClass(), Transform,
		this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Stone->Damage = AttackDamage;
	Stone->FinishSpawning(Transform);
}
