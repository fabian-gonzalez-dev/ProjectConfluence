#include "MageGolem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacter.h"
#include "MageSlam.h"
#include "MageVisuals.h"

AMageGolem::AMageGolem()
{
	InitialHealth = 180.0f;
	InitialMoveSpeed = 140.0f;
	AttackDamage = 25.0f;
	AttackInterval = 3.0f;
	ExperienceReward = 30;
	LootMultiplier = 2.0f;

	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube");
	GetCapsuleComponent()->InitCapsuleSize(60.0f, 85.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));
	Body->SetRelativeScale3D(FVector(0.7f, 1.0f, 0.8f));
	MageVisuals::SetShape(Body, Cube);

	AddPart(TEXT("Head"), Cube, FVector(8.0f, 0.0f, 67.0f), FVector(0.4f, 0.42f, 0.35f), FLinearColor::White);
	AddPart(TEXT("LeftArm"), Cube, FVector(8.0f, -68.0f, -5.0f), FVector(0.35f, 0.32f, 1.05f), FLinearColor::White);
	AddPart(TEXT("RightArm"), Cube, FVector(8.0f, 68.0f, -5.0f), FVector(0.35f, 0.32f, 1.05f), FLinearColor::White);
	AddPart(TEXT("LeftLeg"), Cube, FVector(0.0f, -26.0f, -57.0f), FVector(0.4f, 0.35f, 0.55f), FLinearColor::White);
	AddPart(TEXT("RightLeg"), Cube, FVector(0.0f, 26.0f, -57.0f), FVector(0.4f, 0.35f, 0.55f), FLinearColor::White);
	// From here on, what glows
	AddPart(TEXT("Core"), Cube, FVector(36.0f, 0.0f, 15.0f), FVector(0.06f, 0.3f, 0.3f), FLinearColor::White, FRotator(0.0f, 0.0f, 45.0f));
	AddPart(TEXT("Eyes"), Cube, FVector(29.0f, 0.0f, 70.0f), FVector(0.03f, 0.3f, 0.07f), FLinearColor::White);
}

FLinearColor AMageGolem::GetPartColor(const UStaticMeshComponent* Part) const
{
	constexpr int32 FirstGlowing = 5;
	return Parts.IndexOfByPredicate([Part](const UStaticMeshComponent* Each) { return Each == Part; }) >= FirstGlowing ? GlowColor : Color;
}

void AMageGolem::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < RestEnd)
	{
		return;
	}

	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	if (Now >= NextAttackTime && Offset.Size2D() <= SlamRadius * 0.7f)
	{
		NextAttackTime = Now + AttackInterval;
		RestEnd = Now + AMageSlam::Delay + 0.5;
		AMageSlam::Mark(this, GetFeetLocation() + FVector(0.0f, 0.0f, 5.0f), AttackDamage * DamageScale, SlamRadius);
		return;
	}
	if (!IsTouching(Target))
	{
		AddMovementInput(Offset.GetSafeNormal2D());
	}
}
