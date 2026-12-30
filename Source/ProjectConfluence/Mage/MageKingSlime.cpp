#include "MageKingSlime.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageVisuals.h"

AMageSmallSlime::AMageSmallSlime()
{
	InitialHealth = 20.0f;
	InitialMoveSpeed = 300.0f;
	AttackDamage = 5.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	Color = FLinearColor(0.25f, 0.85f, 0.2f);

	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -6.0f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 0.42f));
}

AMageKingSlime::AMageKingSlime()
{
	BossName = TEXT("King Slime");
	Pet = EMagePetKind::KingSlime;
	Minion = AMageSmallSlime::StaticClass();
	Color = FLinearColor(0.04f, 0.45f, 0.12f);

	GetCapsuleComponent()->InitCapsuleSize(110.0f, 110.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -20.0f));
	Body->SetRelativeScale3D(FVector(2.6f, 2.6f, 1.8f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));

	for (int32 Index = 0; Index < 6; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Crown%d"), Index), TEXT("/Engine/BasicShapes/Cone"),
			FRotator(0.0f, Index * 60.0f, 0.0f).Vector() * 45.0f + FVector(0.0f, 0.0f, 85.0f), FVector(0.35f, 0.35f, 0.6f), FLinearColor(1.0f, 0.6f, 0.05f));
	}
}
