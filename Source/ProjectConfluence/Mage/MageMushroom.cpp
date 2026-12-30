#include "MageMushroom.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "MageCharacter.h"
#include "MageHazard.h"
#include "MageVisuals.h"

AMageMushroomBrute::AMageMushroomBrute()
{
	InitialHealth = 140.0f;
	InitialMoveSpeed = 150.0f;
	AttackDamage = 12.0f;
	AttackInterval = 1.5f;
	ExperienceReward = 30;
	LootMultiplier = 2.0f;
	Color = FLinearColor(0.75f, 0.62f, 0.45f);

	GetCapsuleComponent()->InitCapsuleSize(60.0f, 85.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -25.0f));
	Body->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.05f));
	MageVisuals::SetShape(Body, MageVisuals::Cylinder);

	const FLinearColor Cap(0.5f, 0.05f, 0.3f);
	const FLinearColor Spot(0.9f, 0.85f, 0.7f);
	const FLinearColor Dark(0.02f, 0.01f, 0.02f);
	AddPart(TEXT("Cap"), MageVisuals::Sphere, FVector(0.0f, 0.0f, 40.0f), FVector(1.9f, 1.9f, 1.1f), Cap);
	AddPart(TEXT("TopSpot"), MageVisuals::Sphere, FVector(0.0f, 0.0f, 86.0f), FVector(0.45f, 0.45f, 0.25f), Spot);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Spot%d"), Index), MageVisuals::Sphere,
			FRotator(0.0f, Index * 60.0f + 30.0f, 0.0f).Vector() * 66.0f + FVector(0.0f, 0.0f, 74.0f), FVector(0.32f, 0.32f, 0.22f), Spot);
	}
	AddPart(TEXT("LeftEye"), MageVisuals::Sphere, FVector(38.0f, -15.0f, -20.0f), FVector(0.12f, 0.14f, 0.2f), Dark);
	AddPart(TEXT("RightEye"), MageVisuals::Sphere, FVector(38.0f, 15.0f, -20.0f), FVector(0.12f, 0.14f, 0.2f), Dark);
	AddPart(TEXT("LeftArm"), MageVisuals::Sphere, FVector(12.0f, -58.0f, -35.0f), FVector(0.42f, 0.36f, 0.75f), Color, FRotator(0.0f, 0.0f, -15.0f));
	AddPart(TEXT("RightArm"), MageVisuals::Sphere, FVector(12.0f, 58.0f, -35.0f), FVector(0.42f, 0.36f, 0.75f), Color, FRotator(0.0f, 0.0f, 15.0f));
	AddPart(TEXT("LeftFoot"), MageVisuals::Sphere, FVector(12.0f, -24.0f, -75.0f), FVector(0.6f, 0.42f, 0.2f), Color);
	AddPart(TEXT("RightFoot"), MageVisuals::Sphere, FVector(12.0f, 24.0f, -75.0f), FVector(0.6f, 0.42f, 0.2f), Color);
}

void AMageMushroomBrute::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < RestEnd)
	{
		return;
	}
	if (Now >= NextSporeTime && FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()) <= SporeRange)
	{
		NextSporeTime = Now + SporeInterval;
		RestEnd = Now + 1.0;
		ReleaseSpores();
		return;
	}
	Chase(Target);
}

void AMageMushroomBrute::OnDied()
{
	Super::OnDied();

	ReleaseSpores();
}

void AMageMushroomBrute::ReleaseSpores()
{
	AMageHazard::Leave(AMageSpores::StaticClass(), this, GetFeetLocation() + FVector(0.0f, 0.0f, 4.0f), SporeDamage * DamageScale, SporeRadius);
}
