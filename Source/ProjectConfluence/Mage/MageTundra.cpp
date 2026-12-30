#include "MageTundra.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageWolf::AMageWolf()
{
	InitialHealth = 35.0f;
	InitialMoveSpeed = 420.0f;
	AttackDamage = 9.0f;
	ExperienceReward = 8;
	LootMultiplier = 0.7f;
	Color = FLinearColor(0.42f, 0.47f, 0.55f);

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 45.0f);
	Body->SetRelativeLocation(FVector(-5.0f, 0.0f, 0.0f));
	Body->SetRelativeScale3D(FVector(0.95f, 0.38f, 0.42f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	const FLinearColor Dark(0.2f, 0.23f, 0.3f);
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(46.0f, 0.0f, 20.0f), FVector(0.36f, 0.3f, 0.3f), Color);
	AddPart(TEXT("Snout"), MageVisuals::Cube, FVector(66.0f, 0.0f, 14.0f), FVector(0.22f, 0.12f, 0.1f), Dark);
	AddPart(TEXT("LeftEar"), MageVisuals::Cone, FVector(42.0f, -9.0f, 40.0f), FVector(0.1f, 0.1f, 0.2f), Dark);
	AddPart(TEXT("RightEar"), MageVisuals::Cone, FVector(42.0f, 9.0f, 40.0f), FVector(0.1f, 0.1f, 0.2f), Dark);
	AddPart(TEXT("Tail"), MageVisuals::Cube, FVector(-62.0f, 0.0f, 10.0f), FVector(0.4f, 0.1f, 0.1f), Dark, FRotator(-25.0f, 0.0f, 0.0f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Leg%d"), Index), MageVisuals::Cube, FVector(Index < 2 ? 26.0f : -34.0f, Index % 2 ? 12.0f : -12.0f, -28.0f), FVector(0.1f, 0.1f, 0.34f), Dark);
	}
}

void AMageWolf::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < RetreatEnd)
	{
		AddMovementInput((GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D());
	}
	else if (Chase(Target))
	{
		RetreatEnd = Now + 0.8;
	}
}

AMageWolfPup::AMageWolfPup()
{
	InitialHealth = 20.0f;
	AttackDamage = 5.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	GetCapsuleComponent()->InitCapsuleSize(28.0f, 30.0f);
	GetMesh()->SetRelativeScale3D(FVector(30.0f / 45.0f));
}

AMageFrostBolt::AMageFrostBolt()
{
	Color = FLinearColor(0.15f, 0.55f, 1.0f);
}

void AMageFrostBolt::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplySlow(Caster, Enemy, 0.6f, 1.5f);
}

AMageFrostShaman::AMageFrostShaman()
{
	Projectile = AMageFrostBolt::StaticClass();
	Color = FLinearColor(0.08f, 0.2f, 0.5f);
	HeadColor = FLinearColor(0.5f, 0.75f, 0.9f);

	AddPart(TEXT("Staff"), MageVisuals::Cube, FVector(20.0f, 38.0f, 5.0f), FVector(0.06f, 0.06f, 1.2f), FLinearColor(0.3f, 0.18f, 0.1f));
	AddPart(TEXT("Crystal"), MageVisuals::Cone, FVector(20.0f, 38.0f, 75.0f), FVector(0.2f, 0.2f, 0.3f), FLinearColor(0.3f, 0.85f, 1.0f));
}

AMageIceGolem::AMageIceGolem()
{
	Color = FLinearColor(0.35f, 0.62f, 0.85f);
	GlowColor = FLinearColor(0.02f, 0.15f, 0.9f);
}

AMageFrostGiant::AMageFrostGiant()
{
	BossName = TEXT("Frost Giant");
	Pet = EMagePetKind::FrostGiant;
	Minion = AMageWolfPup::StaticClass();
	InitialHealth = 1800.0f;
	InitialMoveSpeed = 170.0f;
	SpecialInterval = 5.0f;
	SlamDamage = 30.0f;
	Color = FLinearColor(0.3f, 0.5f, 0.75f);

	GetCapsuleComponent()->InitCapsuleSize(100.0f, 160.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f));
	Body->SetRelativeScale3D(FVector(1.2f, 1.8f, 1.5f));
	MageVisuals::SetShape(Body, MageVisuals::Cube);

	const FLinearColor Skin(0.45f, 0.68f, 0.9f);
	const FLinearColor Snow(0.9f, 0.95f, 1.0f);
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(15.0f, 0.0f, 130.0f), FVector(0.85f, 0.85f, 0.85f), Skin);
	AddPart(TEXT("Beard"), MageVisuals::Cone, FVector(50.0f, 0.0f, 90.0f), FVector(0.5f, 0.7f, 0.8f), Snow, FRotator(0.0f, 0.0f, 180.0f));
	AddPart(TEXT("Eyes"), MageVisuals::Cube, FVector(54.0f, 0.0f, 142.0f), FVector(0.06f, 0.5f, 0.08f), FLinearColor(0.05f, 0.9f, 1.0f));
	AddPart(TEXT("LeftArm"), MageVisuals::Cube, FVector(20.0f, -122.0f, 5.0f), FVector(0.55f, 0.5f, 1.9f), Skin);
	AddPart(TEXT("RightArm"), MageVisuals::Cube, FVector(20.0f, 122.0f, 5.0f), FVector(0.55f, 0.5f, 1.9f), Skin);
	AddPart(TEXT("LeftLeg"), MageVisuals::Cube, FVector(0.0f, -45.0f, -108.0f), FVector(0.65f, 0.6f, 1.05f), Skin);
	AddPart(TEXT("RightLeg"), MageVisuals::Cube, FVector(0.0f, 45.0f, -108.0f), FVector(0.65f, 0.6f, 1.05f), Skin);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Shard%d"), Index), MageVisuals::Cone, FVector(-20.0f, (Index - 1.5f) * 45.0f, 115.0f), FVector(0.3f, 0.3f, 0.7f), Snow, FRotator(0.0f, 0.0f, (Index - 1.5f) * 18.0f));
	}
}

float AMageFrostGiant::SpecialAttack(const AMageCharacter* Target)
{
	const FVector Center = Target->GetActorLocation();
	SetActorRotation((Center - GetActorLocation()).GetSafeNormal2D().Rotation());
	MarkSlam(Center, 250.0f);
	const float Start = FMath::FRandRange(0.0f, 120.0f);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		MarkSlam(Center + FRotator(0.0f, Start + Index * 120.0f, 0.0f).Vector() * 480.0f, 200.0f);
	}
	return 1.6f;
}

AMageSnowHare::AMageSnowHare()
{
	KindName = TEXT("Snow Hare");
	InitialMoveSpeed = 240.0f;
	Ingredient = EMageFood::RawMeat;
	Color = FLinearColor(0.75f, 0.8f, 0.88f);
	NoseColor = FLinearColor(0.35f, 0.4f, 0.5f);
	// The beak becomes the ears
	Nose->SetRelativeLocationAndRotation(FVector(16.0f, 0.0f, 38.0f), FRotator(15.0f, 0.0f, 0.0f));
	Nose->SetRelativeScale3D(FVector(0.08f, 0.2f, 0.32f));
}

AMageTundraZone::AMageTundraZone()
{
	ZoneName = TEXT("Frozen Peaks");
	Inhabitants = TEXT("Wolves, frost shamans and ice golems");
	Tier = 4;
	MaxLevel = 40;
	Enemies.Reset();
	Enemies.Add({ AMageWolf::StaticClass(), 6, 3 });
	Enemies.Add({ AMageFrostShaman::StaticClass(), 2, 1 });
	Enemies.Add({ AMageIceGolem::StaticClass(), 1, 1 });
	Animals.Reset();
	Animals.Add({ AMageSnowHare::StaticClass(), 4, 1 });
	Boss = AMageFrostGiant::StaticClass();

	Exposure = 0.6f;
	Tint = FLinearColor(0.85f, 0.97f, 1.15f);
}
