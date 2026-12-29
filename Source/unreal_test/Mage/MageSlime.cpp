#include "MageSlime.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageSlime::AMageSlime()
{
	PrimaryActorTick.bCanEverTick = true;

	bIsEnemy = true;
	InitialHealth = 60.0f;
	InitialMoveSpeed = 220.0f;
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 45.0f);
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	// Hangs from the (empty) character mesh because that is what the engine smooths on clients
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetMesh());
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	Body->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.7f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));
}

void AMageSlime::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Body, FLinearColor(0.1f, 0.7f, 0.15f));
}

void AMageSlime::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !IsAlive())
	{
		return;
	}

	AMageCharacter* Target = FindNearestPlayer();
	if (!Target)
	{
		return;
	}

	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	AddMovementInput(Offset.GetSafeNormal2D());

	const float ContactDistance = GetSimpleCollisionRadius() + Target->GetSimpleCollisionRadius() + 15.0f;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Offset.Size2D() <= ContactDistance && FMath::Abs(Offset.Z) <= 150.0f && Now >= NextAttackTime)
	{
		NextAttackTime = Now + AttackInterval;
		MageCombat::ApplyDamage(this, Target, ContactDamage);
	}
}

AMageCharacter* AMageSlime::FindNearestPlayer() const
{
	AMageCharacter* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		const double Distance = FVector::DistSquared(Player->GetActorLocation(), GetActorLocation());
		if (Player->IsAlive() && Distance < NearestDistance)
		{
			Nearest = Player;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

void AMageSlime::OnDied()
{
	// Not destroyed right away, so that clients receive the death
	SetLifeSpan(1.0f);
}
