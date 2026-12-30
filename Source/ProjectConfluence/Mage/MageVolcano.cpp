#include "MageVolcano.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"

namespace
{
	const FLinearColor Lava(1.0f, 0.25f, 0.01f);
	const FLinearColor Ash(0.05f, 0.035f, 0.035f);
}

AMageMagmaSlime::AMageMagmaSlime()
{
	InitialHealth = 70.0f;
	InitialMoveSpeed = 240.0f;
	AttackDamage = 8.0f;
	ExperienceReward = 11;
	Color = FLinearColor(0.9f, 0.16f, 0.01f);

	// Pieces of cooled crust
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FRotator Around(35.0f, Index * 72.0f, 0.0f);
		AddPart(*FString::Printf(TEXT("Crust%d"), Index), MageVisuals::Cube, FVector(0.0f, 0.0f, -10.0f) + Around.Vector() * FVector(44.0f, 44.0f, 40.0f), FVector(0.2f, 0.32f, 0.26f), Ash, Around);
	}
}

void AMageMagmaSlime::UpdateBehavior(AMageCharacter* Target)
{
	if (Chase(Target))
	{
		MageCombat::ApplyBurn(this, Target, 4.0f * DamageScale, 2.0f);
	}
}

AMageEmber::AMageEmber()
{
	InitialHealth = 20.0f;
	InitialMoveSpeed = 300.0f;
	AttackDamage = 3.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	GetMesh()->SetRelativeScale3D(FVector(28.0f / 45.0f));
}

AMageImpFire::AMageImpFire()
{
	Color = FLinearColor(1.0f, 0.3f, 0.0f);
}

void AMageImpFire::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplyBurn(Caster, Enemy, Damage * 0.4f, 2.0f);
}

AMageImp::AMageImp()
{
	InitialMoveSpeed = 320.0f;
	AttackDamage = 8.0f;
	Projectile = AMageImpFire::StaticClass();
	Color = FLinearColor(0.35f, 0.02f, 0.02f);
	HeadColor = FLinearColor(0.7f, 0.06f, 0.03f);

	AddPart(TEXT("LeftHorn"), MageVisuals::Cone, FVector(8.0f, -15.0f, 62.0f), FVector(0.1f, 0.1f, 0.28f), Ash, FRotator(0.0f, 0.0f, -20.0f));
	AddPart(TEXT("RightHorn"), MageVisuals::Cone, FVector(8.0f, 15.0f, 62.0f), FVector(0.1f, 0.1f, 0.28f), Ash, FRotator(0.0f, 0.0f, 20.0f));
	AddPart(TEXT("LeftWing"), MageVisuals::Cube, FVector(-22.0f, -30.0f, 5.0f), FVector(0.04f, 0.5f, 0.35f), Ash, FRotator(0.0f, 25.0f, 15.0f));
	AddPart(TEXT("RightWing"), MageVisuals::Cube, FVector(-22.0f, 30.0f, 5.0f), FVector(0.04f, 0.5f, 0.35f), Ash, FRotator(0.0f, -25.0f, -15.0f));
}

AMageMagmaGolem::AMageMagmaGolem()
{
	Color = FLinearColor(0.09f, 0.06f, 0.06f);
	GlowColor = Lava;
}

AMageMagmaLord::AMageMagmaLord()
{
	BossName = TEXT("Magma Lord");
	Pet = EMagePetKind::MagmaLord;
	Minion = AMageEmber::StaticClass();
	InitialHealth = 2000.0f;
	InitialMoveSpeed = 180.0f;
	SpecialInterval = 4.5f;
	Color = Ash;

	GetCapsuleComponent()->InitCapsuleSize(110.0f, 150.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 15.0f));
	Body->SetRelativeScale3D(FVector(1.6f, 2.0f, 1.7f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	AddPart(TEXT("Lava"), MageVisuals::Cone, FVector(0.0f, 0.0f, -90.0f), FVector(2.2f, 2.2f, 1.2f), Lava);
	AddPart(TEXT("Belt"), MageVisuals::Cube, FVector(0.0f, 0.0f, 10.0f), FVector(1.55f, 1.95f, 0.12f), Lava, FRotator(0.0f, 0.0f, 12.0f));
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(35.0f, 0.0f, 115.0f), FVector(0.8f, 0.8f, 0.75f), Ash);
	AddPart(TEXT("Eyes"), MageVisuals::Cube, FVector(72.0f, 0.0f, 122.0f), FVector(0.08f, 0.45f, 0.1f), FLinearColor(1.0f, 0.7f, 0.05f));
	AddPart(TEXT("LeftHorn"), MageVisuals::Cone, FVector(30.0f, -40.0f, 160.0f), FVector(0.28f, 0.28f, 0.8f), Lava, FRotator(0.0f, 0.0f, -25.0f));
	AddPart(TEXT("RightHorn"), MageVisuals::Cone, FVector(30.0f, 40.0f, 160.0f), FVector(0.28f, 0.28f, 0.8f), Lava, FRotator(0.0f, 0.0f, 25.0f));
	AddPart(TEXT("LeftFist"), MageVisuals::Sphere, FVector(60.0f, -125.0f, -20.0f), FVector(0.8f), Ash);
	AddPart(TEXT("RightFist"), MageVisuals::Sphere, FVector(60.0f, 125.0f, -20.0f), FVector(0.8f), Ash);
}

float AMageMagmaLord::SpecialAttack(const AMageCharacter* Target)
{
	bEruption = !bEruption;
	if (!bEruption)
	{
		ThrowFan(AMageImpFire::StaticClass(), Target, 9, 12.0f, 12.0f);
		return 0.8f;
	}

	// The third one is under the player, so running straight away does not help
	const FVector Step = (Target->GetActorLocation() - GetActorLocation()) / 3.0;
	SetActorRotation(Step.GetSafeNormal2D().Rotation());
	for (int32 Index = 1; Index <= 4; ++Index)
	{
		MarkSlam(GetActorLocation() + Step * Index, 230.0f);
	}
	return 1.6f;
}

AMageAshBoar::AMageAshBoar()
{
	KindName = TEXT("Ash Boar");
	Color = FLinearColor(0.16f, 0.12f, 0.12f);
	NoseColor = FLinearColor(0.7f, 0.2f, 0.08f);
}

AMageVolcanoZone::AMageVolcanoZone()
{
	ZoneName = TEXT("Ember Volcano");
	Inhabitants = TEXT("Imps, magma slimes and magma golems");
	Tier = 5;
	MaxLevel = 50;
	Enemies.Reset();
	Enemies.Add({ AMageMagmaSlime::StaticClass(), 4, 2 });
	Enemies.Add({ AMageImp::StaticClass(), 2, 1 });
	Enemies.Add({ AMageMagmaGolem::StaticClass(), 1, 1 });
	Animals.Reset();
	Animals.Add({ AMageAshBoar::StaticClass(), 4, 1 });
	Boss = AMageMagmaLord::StaticClass();

	Exposure = -0.5f;
	Tint = FLinearColor(1.18f, 0.88f, 0.78f);
}
