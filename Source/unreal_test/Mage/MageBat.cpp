#include "MageBat.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacter.h"
#include "MageVisuals.h"

AMageBat::AMageBat()
{
	InitialHealth = 20.0f;
	InitialMoveSpeed = 380.0f;
	AttackDamage = 5.0f;
	ExperienceReward = 4;
	LootMultiplier = 0.5f;
	Color = FLinearColor(0.12f, 0.05f, 0.2f);

	GetCapsuleComponent()->InitCapsuleSize(35.0f, 50.0f);
	Body->SetRelativeScale3D(FVector(0.5f, 0.4f, 0.4f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));

	LeftWing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftWing"));
	RightWing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightWing"));
	for (UStaticMeshComponent* Wing : {LeftWing.Get(), RightWing.Get()})
	{
		Wing->SetupAttachment(GetMesh());
		Wing->SetRelativeScale3D(FVector(0.35f, 0.6f, 0.04f));
		MageVisuals::SetShape(Wing, TEXT("/Engine/BasicShapes/Cube"));
	}
}

void AMageBat::BeginPlay()
{
	Super::BeginPlay();

	Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
	MageVisuals::SetColor(LeftWing, Color);
	MageVisuals::SetColor(RightWing, Color);
}

void AMageBat::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds() + Phase;
	const float Height = 20.0f + FMath::Sin(Time * 4.0f) * 10.0f;
	const float Flap = FMath::Sin(Time * 25.0f) * 40.0f;
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, Height));

	// Each wing turns around its inner edge. The engine cube is 100 wide
	for (const float Side : {-1.0f, 1.0f})
	{
		UStaticMeshComponent* Wing = Side < 0.0f ? LeftWing : RightWing;
		const FRotator Rotation(0.0f, 0.0f, -Side * Flap);
		Wing->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, Height) + Rotation.RotateVector(FVector(0.0f, Side * 40.0f, 0.0f)), Rotation);
	}
}

void AMageBat::UpdateBehavior(AMageCharacter* Target)
{
	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	const FVector Forward = Offset.GetSafeNormal2D();
	const FVector Side(-Forward.Y, Forward.X, 0.0f);

	// Straight in when close, so that it does not miss
	const float Zigzag = Offset.Size2D() > 250.0f ? FMath::Sin((GetWorld()->GetTimeSeconds() + Phase) * 5.0f) * 0.8f : 0.0f;
	AddMovementInput((Forward + Side * Zigzag).GetSafeNormal());
	TryContactAttack(Target);
}
