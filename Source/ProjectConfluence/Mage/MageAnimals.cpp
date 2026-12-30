#include "MageAnimals.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageLoot.h"
#include "MageResourceNode.h"
#include "MageVisuals.h"

AMageAnimal::AMageAnimal()
{
	AttackDamage = 0.0f;
	ExperienceReward = 0;

	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(GetMesh());
	MageVisuals::SetShape(Head, TEXT("/Engine/BasicShapes/Sphere"));
	Nose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Nose"));
	Nose->SetupAttachment(GetMesh());
}

void AMageAnimal::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Head, Color);
	MageVisuals::SetColor(Nose, NoseColor);
}

void AMageAnimal::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float Health = GetAttributes()->GetHealth();
	if (Health < LastHealth)
	{
		FleeEnd = Now + 3.0;
	}
	LastHealth = Health;

	if (bFleeing != (Now < FleeEnd))
	{
		bFleeing = !bFleeing;
		SetSpeedFactor(bFleeing ? 2.0f : 1.0f);
	}
	if (bFleeing)
	{
		AddMovementInput((GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D());
		return;
	}

	if (Now >= NextTurnTime)
	{
		NextTurnTime = Now + FMath::FRandRange(1.5, 4.0);
		Direction = FMath::RandBool() ? FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() : FVector::ZeroVector;
	}
	AddMovementInput(Direction, 0.6f);
}

void AMageAnimal::DropLoot(const AMageCharacter* Player) const
{
	if (APlayerController* Looter = Player->GetController<APlayerController>())
	{
		AMageLoot::Drop(Looter, Ingredient, GetFeetLocation());
	}
}

void AMageAnimal::OnDied()
{
	Super::OnDied();

	const FTransform Transform(FRotator(0.0f, GetActorRotation().Yaw, 0.0f), GetFeetLocation());
	AMageCarcass* Carcass = GetWorld()->SpawnActorDeferred<AMageCarcass>(AMageCarcass::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Carcass->Animal = GetClass();
	Carcass->Tier = Tier;
	Carcass->FinishSpawning(Transform);
}

AMageChicken::AMageChicken()
{
	KindName = TEXT("Chicken");
	InitialHealth = 20.0f;
	InitialMoveSpeed = 180.0f;
	Ingredient = EMageFood::RawChicken;
	Color = FLinearColor(0.85f, 0.82f, 0.75f);
	NoseColor = FLinearColor(1.0f, 0.4f, 0.02f);

	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -5.0f));
	Body->SetRelativeScale3D(FVector(0.5f, 0.4f, 0.4f));
	Head->SetRelativeLocation(FVector(20.0f, 0.0f, 20.0f));
	Head->SetRelativeScale3D(FVector(0.24f));
	Nose->SetRelativeLocationAndRotation(FVector(36.0f, 0.0f, 20.0f), FRotator(-90.0f, 0.0f, 0.0f));
	Nose->SetRelativeScale3D(FVector(0.1f, 0.1f, 0.14f));
	MageVisuals::SetShape(Nose, TEXT("/Engine/BasicShapes/Cone"));
}

AMagePig::AMagePig()
{
	KindName = TEXT("Pig");
	InitialHealth = 50.0f;
	InitialMoveSpeed = 140.0f;
	Ingredient = EMageFood::RawMeat;
	Color = FLinearColor(0.9f, 0.4f, 0.42f);
	NoseColor = FLinearColor(0.7f, 0.2f, 0.25f);

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 42.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -5.0f));
	Body->SetRelativeScale3D(FVector(1.1f, 0.7f, 0.65f));
	Head->SetRelativeLocation(FVector(55.0f, 0.0f, 10.0f));
	Head->SetRelativeScale3D(FVector(0.45f));
	Nose->SetRelativeLocationAndRotation(FVector(78.0f, 0.0f, 8.0f), FRotator(-90.0f, 0.0f, 0.0f));
	Nose->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.1f));
	MageVisuals::SetShape(Nose, TEXT("/Engine/BasicShapes/Cylinder"));
}
