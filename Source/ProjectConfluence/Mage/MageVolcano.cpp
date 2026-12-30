#include "MageVolcano.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageHazard.h"
#include "MageVisuals.h"

namespace
{
	const FLinearColor Lava(1.0f, 0.25f, 0.01f);
	const FLinearColor Ash(0.05f, 0.035f, 0.035f);
}

AMageSalamander::AMageSalamander()
{
	InitialHealth = 60.0f;
	InitialMoveSpeed = 330.0f;
	AttackDamage = 9.0f;
	ExperienceReward = 12;
	Color = FLinearColor(0.3f, 0.03f, 0.01f);

	GetCapsuleComponent()->InitCapsuleSize(40.0f, 40.0f);
	Body->SetRelativeLocation(FVector(-5.0f, 0.0f, -14.0f));
	Body->SetRelativeScale3D(FVector(1.25f, 0.5f, 0.38f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	const FLinearColor Glow(1.0f, 0.75f, 0.05f);
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(62.0f, 0.0f, -10.0f), FVector(0.5f, 0.42f, 0.3f), Color);
	AddPart(TEXT("LeftEye"), MageVisuals::Sphere, FVector(70.0f, -15.0f, 2.0f), FVector(0.12f), Glow);
	AddPart(TEXT("RightEye"), MageVisuals::Sphere, FVector(70.0f, 15.0f, 2.0f), FVector(0.12f), Glow);
	AddPart(TEXT("Tail"), MageVisuals::Cone, FVector(-92.0f, 0.0f, -14.0f), FVector(0.3f, 0.3f, 0.95f), Lava, FRotator(88.0f, 0.0f, 0.0f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		// Flames along its back, and the legs to the sides
		AddPart(*FString::Printf(TEXT("Crest%d"), Index), MageVisuals::Cone, FVector(32.0f - Index * 24.0f, 0.0f, 14.0f), FVector(0.17f, 0.12f, 0.34f), Lava, FRotator(25.0f, 0.0f, 0.0f));
		const float Side = Index % 2 ? 1.0f : -1.0f;
		AddPart(*FString::Printf(TEXT("Leg%d"), Index), MageVisuals::Cube, FVector(Index < 2 ? 30.0f : -34.0f, Side * 32.0f, -28.0f), FVector(0.14f, 0.4f, 0.12f), Color, FRotator(0.0f, 0.0f, Side * 20.0f));
	}
}

void AMageSalamander::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Here = GetActorLocation();

	// It also turns around when something stops it
	const bool bBlocked = Now >= RunStart + 0.4 && GetVelocity().Size2D() < 60.0;
	if (Now >= RunEnd || bBlocked || FVector::Dist2D(Here, RunGoal) < 60.0)
	{
		const FVector Offset = Target->GetActorLocation() - Here;
		const FVector Forward = Offset.GetSafeNormal2D();
		const FVector Side = FVector(-Forward.Y, Forward.X, 0.0f) * (FMath::RandBool() ? 1.0f : -1.0f);
		// From afar it first gets close, so that it does not run to where the player no longer is. Then it brushes past, since it
		// cannot go through
		const double Distance = Offset.Size2D() > 900.0 ? Offset.Size2D() - 600.0 : Offset.Size2D() + Overrun;
		RunGoal = Here + Forward * Distance + Side * 90.0 * Distance / FMath::Max(Offset.Size2D(), 90.0);
		RunStart = Now;
		RunEnd = Now + Distance / InitialMoveSpeed + 0.5;
	}
	AddMovementInput((RunGoal - Here).GetSafeNormal2D());

	if (TryContactAttack(Target))
	{
		MageCombat::ApplyBurn(this, Target, 4.0f * DamageScale, 2.0f);
	}
	if (TrailRadius > 0.0f && !GetCharacterMovement()->IsFalling() && FVector::Dist2D(Here, LastFlame) >= TrailRadius * 1.5)
	{
		LastFlame = Here;
		AMageHazard::Leave(AMageFlames::StaticClass(), this, GetFeetLocation() + FVector(0.0f, 0.0f, 3.0f), TrailDamage * DamageScale, TrailRadius);
	}
}

AMageSalamanderling::AMageSalamanderling()
{
	InitialHealth = 20.0f;
	InitialMoveSpeed = 300.0f;
	AttackDamage = 3.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	TrailRadius = 0.0f;
	GetCapsuleComponent()->InitCapsuleSize(25.0f, 25.0f);
	GetMesh()->SetRelativeScale3D(FVector(25.0f / 40.0f));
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
	Minion = AMageSalamanderling::StaticClass();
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
	Inhabitants = TEXT("Imps, fire salamanders and magma golems");
	Tier = 5;
	MaxLevel = 50;
	Enemies.Reset();
	Enemies.Add({ AMageSalamander::StaticClass(), 4, 2 });
	Enemies.Add({ AMageImp::StaticClass(), 2, 1 });
	Enemies.Add({ AMageMagmaGolem::StaticClass(), 1, 1 });
	Animals.Reset();
	Animals.Add({ AMageAshBoar::StaticClass(), 4, 1 });
	Boss = AMageMagmaLord::StaticClass();

	Exposure = -0.5f;
	Tint = FLinearColor(1.18f, 0.88f, 0.78f);
}
