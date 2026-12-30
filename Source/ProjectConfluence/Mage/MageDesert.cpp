#include "MageDesert.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageBeetle.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"

namespace
{
	/** Legs, claws and a tail that curls over its back. Scale is that of a common scorpion */
	void ForEachScorpionPart(float Scale, float FloorZ,
		TFunctionRef<void(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Size, const FRotator& Rotation)> Add)
	{
		const auto Place = [=](float X, float Y, float Z) { return FVector(X * Scale, Y * Scale, FloorZ + Z * Scale); };
		for (const int32 Side : { -1, 1 })
		{
			const TCHAR* Letter = Side < 0 ? TEXT("Left") : TEXT("Right");
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Add(*FString::Printf(TEXT("%sLeg%d"), Letter, Index), MageVisuals::Cube, Place(-20.0f + Index * 18.0f, Side * 40.0f, 12.0f), FVector(0.06f, 0.45f, 0.06f) * Scale, FRotator(0.0f, 0.0f, Side * 28.0f));
			}
			Add(*FString::Printf(TEXT("%sArm"), Letter), MageVisuals::Cube, Place(42.0f, Side * 30.0f, 20.0f), FVector(0.45f, 0.09f, 0.09f) * Scale, FRotator(0.0f, Side * 25.0f, 0.0f));
			Add(*FString::Printf(TEXT("%sClaw"), Letter), MageVisuals::Sphere, Place(68.0f, Side * 38.0f, 20.0f), FVector(0.36f, 0.2f, 0.16f) * Scale, FRotator::ZeroRotator);
		}
		Add(TEXT("Tail0"), MageVisuals::Sphere, Place(-48.0f, 0.0f, 32.0f), FVector(0.3f, 0.22f, 0.22f) * Scale, FRotator::ZeroRotator);
		Add(TEXT("Tail1"), MageVisuals::Sphere, Place(-62.0f, 0.0f, 54.0f), FVector(0.22f, 0.2f, 0.3f) * Scale, FRotator::ZeroRotator);
		Add(TEXT("Tail2"), MageVisuals::Sphere, Place(-54.0f, 0.0f, 78.0f), FVector(0.24f, 0.19f, 0.26f) * Scale, FRotator::ZeroRotator);
		Add(TEXT("Sting"), MageVisuals::Cone, Place(-32.0f, 0.0f, 88.0f), FVector(0.17f, 0.17f, 0.32f) * Scale, FRotator(-105.0f, 0.0f, 0.0f));
	}
}

AMageScorpion::AMageScorpion()
{
	InitialHealth = 55.0f;
	InitialMoveSpeed = 300.0f;
	AttackDamage = 6.0f;
	AttackInterval = 1.5f;
	ExperienceReward = 13;
	Color = FLinearColor(0.35f, 0.13f, 0.03f);

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 45.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -22.0f));
	Body->SetRelativeScale3D(FVector(0.85f, 0.5f, 0.32f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);
	ForEachScorpionPart(1.0f, -45.0f, [this](const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Size, const FRotator& Rotation)
	{
		AddPart(Name, Shape, Location, Size, Shape == MageVisuals::Cone ? FLinearColor(0.35f, 0.9f, 0.05f) : FLinearColor(0.5f, 0.2f, 0.05f), Rotation);
	});
}

void AMageScorpion::UpdateBehavior(AMageCharacter* Target)
{
	if (Chase(Target))
	{
		MageCombat::ApplyBurn(this, Target, 4.0f * DamageScale, 3.0f);
	}
}

AMageSmallScorpion::AMageSmallScorpion()
{
	InitialHealth = 20.0f;
	AttackDamage = 3.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	GetMesh()->SetRelativeScale3D(FVector(28.0f / 45.0f));
}

AMageMummy::AMageMummy()
{
	InitialHealth = 130.0f;
	InitialMoveSpeed = 150.0f;
	AttackDamage = 20.0f;
	AttackInterval = 1.5f;
	ExperienceReward = 20;
	LootMultiplier = 1.5f;
	Color = FLinearColor(0.62f, 0.52f, 0.33f);

	GetCapsuleComponent()->InitCapsuleSize(40.0f, 85.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	Body->SetRelativeScale3D(FVector(0.4f, 0.55f, 0.7f));
	MageVisuals::SetShape(Body, MageVisuals::Cylinder);

	const FLinearColor Band(0.42f, 0.33f, 0.18f);
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(2.0f, 0.0f, 60.0f), FVector(0.38f), Color);
	AddPart(TEXT("Eyes"), MageVisuals::Cube, FVector(20.0f, 0.0f, 63.0f), FVector(0.04f, 0.2f, 0.05f), FLinearColor(0.1f, 1.0f, 0.6f));
	// Always straight ahead, of course
	AddPart(TEXT("LeftArm"), MageVisuals::Cube, FVector(40.0f, -22.0f, 25.0f), FVector(0.65f, 0.13f, 0.13f), Color);
	AddPart(TEXT("RightArm"), MageVisuals::Cube, FVector(40.0f, 22.0f, 25.0f), FVector(0.65f, 0.13f, 0.13f), Color);
	AddPart(TEXT("LeftLeg"), MageVisuals::Cube, FVector(0.0f, -14.0f, -57.0f), FVector(0.2f, 0.2f, 0.56f), Band);
	AddPart(TEXT("RightLeg"), MageVisuals::Cube, FVector(0.0f, 14.0f, -57.0f), FVector(0.2f, 0.2f, 0.56f), Band);
	AddPart(TEXT("Band0"), MageVisuals::Cube, FVector(0.0f, 0.0f, 18.0f), FVector(0.42f, 0.57f, 0.06f), Band, FRotator(0.0f, 0.0f, 20.0f));
	AddPart(TEXT("Band1"), MageVisuals::Cube, FVector(0.0f, 0.0f, -8.0f), FVector(0.42f, 0.57f, 0.06f), Band, FRotator(0.0f, 0.0f, -15.0f));
}

AMageVenom::AMageVenom()
{
	Color = FLinearColor(0.35f, 0.9f, 0.05f);
	Mesh->SetRelativeScale3D(FVector(0.4f));
	Light->SetAttenuationRadius(250.0f);
	Movement->InitialSpeed = 750.0f;
	Movement->MaxSpeed = 750.0f;
}

void AMageVenom::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplyBurn(Caster, Enemy, Damage * 0.3f, 3.0f);
}

AMageEmperorScorpion::AMageEmperorScorpion()
{
	BossName = TEXT("Emperor Scorpion");
	Pet = EMagePetKind::EmperorScorpion;
	Minion = AMageSmallScorpion::StaticClass();
	InitialMoveSpeed = 230.0f;
	SpecialInterval = 4.0f;
	Color = FLinearColor(0.1f, 0.03f, 0.03f);

	GetCapsuleComponent()->InitCapsuleSize(110.0f, 110.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -45.0f));
	Body->SetRelativeScale3D(FVector(2.4f, 1.5f, 1.0f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);
	ForEachScorpionPart(2.8f, -110.0f, [this](const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Size, const FRotator& Rotation)
	{
		AddPart(Name, Shape, Location, Size, Shape == MageVisuals::Cone ? FLinearColor(0.35f, 0.9f, 0.05f) : FLinearColor(0.25f, 0.07f, 0.04f), Rotation);
	});
}

float AMageEmperorScorpion::SpecialAttack(const AMageCharacter* Target)
{
	bAllAround = !bAllAround;
	if (bAllAround)
	{
		ThrowFan(AMageVenom::StaticClass(), Target, 7, 11.0f, 12.0f);
	}
	else
	{
		ThrowFan(AMageVenom::StaticClass(), Target, 16, 22.5f, 12.0f);
	}
	return 0.8f;
}

AMageCamel::AMageCamel()
{
	KindName = TEXT("Camel");
	Color = FLinearColor(0.55f, 0.36f, 0.16f);
	NoseColor = FLinearColor(0.35f, 0.2f, 0.1f);
	Head->SetRelativeLocation(FVector(62.0f, 0.0f, 40.0f));
	Nose->SetRelativeLocation(FVector(83.0f, 0.0f, 37.0f));
}

AMageDesertZone::AMageDesertZone()
{
	ZoneName = TEXT("Sunken Dunes");
	Inhabitants = TEXT("Scorpions, mummies and beetles");
	Tier = 3;
	MaxLevel = 30;
	Enemies.Reset();
	Enemies.Add({ AMageScorpion::StaticClass(), 4, 2 });
	Enemies.Add({ AMageMummy::StaticClass(), 2, 1 });
	Enemies.Add({ AMageBeetle::StaticClass(), 1, 1 });
	Animals.Reset();
	Animals.Add({ AMageCamel::StaticClass(), 4, 1 });
	Boss = AMageEmperorScorpion::StaticClass();

	Exposure = 0.3f;
	Tint = FLinearColor(1.12f, 0.98f, 0.78f);
}
