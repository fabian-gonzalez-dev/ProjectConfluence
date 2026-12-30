#include "MageCave.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageBat.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageResourceNode.h"
#include "MageVisuals.h"

namespace
{
	/** A leg goes up from the body and then down to the floor. Scale is that of a common spider */
	void ForEachLeg(float Scale, float FloorZ, TFunctionRef<void(const FString& Name, const FVector& Location, const FRotator& Rotation, const FVector& Size)> Add)
	{
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const float Yaw = (Index < 4 ? 30.0f : 210.0f) + (Index % 4) * 40.0f;
			const FVector Out = FRotator(0.0f, Yaw, 0.0f).Vector();
			const FVector Hip = Out * 18.0f * Scale + FVector(0.0f, 0.0f, FloorZ + 28.0f * Scale);
			const FVector Knee = Out * 42.0f * Scale + FVector(0.0f, 0.0f, FloorZ + 48.0f * Scale);
			const FVector Foot = Out * 70.0f * Scale + FVector(0.0f, 0.0f, FloorZ);
			// The engine cube is 100 wide
			const float Thickness = 0.06f * Scale;
			Add(FString::Printf(TEXT("Thigh%d"), Index), (Hip + Knee) * 0.5f, (Knee - Hip).Rotation(), FVector((Knee - Hip).Size() / 100.0f, Thickness, Thickness));
			Add(FString::Printf(TEXT("Shin%d"), Index), (Knee + Foot) * 0.5f, (Foot - Knee).Rotation(), FVector((Foot - Knee).Size() / 100.0f, Thickness, Thickness));
		}
	}
}

AMageSpider::AMageSpider()
{
	InitialHealth = 45.0f;
	InitialMoveSpeed = 270.0f;
	AttackDamage = 12.0f;
	ExperienceReward = 12;
	Color = FLinearColor(0.05f, 0.03f, 0.06f);

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 45.0f);
	Body->SetRelativeLocation(FVector(-22.0f, 0.0f, -8.0f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.52f, 0.45f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(16.0f, 0.0f, -14.0f), FVector(0.34f, 0.32f, 0.28f), Color);
	AddPart(TEXT("LeftEye"), MageVisuals::Sphere, FVector(30.0f, -6.0f, -8.0f), FVector(0.08f), FLinearColor(1.0f, 0.03f, 0.03f));
	AddPart(TEXT("RightEye"), MageVisuals::Sphere, FVector(30.0f, 6.0f, -8.0f), FVector(0.08f), FLinearColor(1.0f, 0.03f, 0.03f));
	ForEachLeg(1.0f, -45.0f, [this](const FString& Name, const FVector& Location, const FRotator& Rotation, const FVector& Size)
	{
		AddPart(*Name, MageVisuals::Cube, Location, Size, FLinearColor(0.14f, 0.08f, 0.12f), Rotation);
	});
}

void AMageSpider::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Offset = Target->GetActorLocation() - GetActorLocation();
	if (CrouchEnd > 0.0)
	{
		if (Now >= CrouchEnd)
		{
			constexpr float Flight = 0.55f;
			CrouchEnd = 0.0;
			NextLeapTime = Now + LeapInterval;
			FVector Velocity = (LeapTarget - GetActorLocation()) / Flight;
			Velocity.Z = -GetCharacterMovement()->GetGravityZ() * Flight * 0.5f;
			LaunchCharacter(Velocity, true, true);
		}
		return;
	}
	if (GetCharacterMovement()->IsFalling())
	{
		TryContactAttack(Target);
		return;
	}
	if (Now >= NextLeapTime && Offset.Size2D() <= LeapRange && Offset.Size2D() >= 200.0)
	{
		CrouchEnd = Now + 0.5;
		LeapTarget = Target->GetActorLocation();
		SetActorRotation(Offset.GetSafeNormal2D().Rotation());
		return;
	}
	Chase(Target);
}

AMageRat::AMageRat()
{
	InitialHealth = 25.0f;
	InitialMoveSpeed = 360.0f;
	AttackDamage = 4.0f;
	AttackInterval = 1.2f;
	ExperienceReward = 5;
	LootMultiplier = 0.5f;
	Color = FLinearColor(0.2f, 0.15f, 0.13f);

	GetCapsuleComponent()->InitCapsuleSize(30.0f, 30.0f);
	Body->SetRelativeLocation(FVector(-8.0f, 0.0f, -8.0f));
	Body->SetRelativeScale3D(FVector(0.7f, 0.4f, 0.38f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	const FLinearColor Skin(0.75f, 0.35f, 0.35f);
	const FLinearColor Eye(1.0f, 0.05f, 0.02f);
	AddPart(TEXT("Head"), MageVisuals::Cone, FVector(34.0f, 0.0f, -8.0f), FVector(0.28f, 0.28f, 0.42f), Color, FRotator(-95.0f, 0.0f, 0.0f));
	AddPart(TEXT("Nose"), MageVisuals::Sphere, FVector(55.0f, 0.0f, -10.0f), FVector(0.07f), Skin);
	AddPart(TEXT("LeftEar"), MageVisuals::Sphere, FVector(20.0f, -13.0f, 8.0f), FVector(0.06f, 0.18f, 0.18f), Skin);
	AddPart(TEXT("RightEar"), MageVisuals::Sphere, FVector(20.0f, 13.0f, 8.0f), FVector(0.06f, 0.18f, 0.18f), Skin);
	AddPart(TEXT("LeftEye"), MageVisuals::Sphere, FVector(34.0f, -8.0f, -1.0f), FVector(0.06f), Eye);
	AddPart(TEXT("RightEye"), MageVisuals::Sphere, FVector(34.0f, 8.0f, -1.0f), FVector(0.06f), Eye);
	AddPart(TEXT("Tail"), MageVisuals::Cone, FVector(-66.0f, 0.0f, -8.0f), FVector(0.07f, 0.07f, 0.6f), Skin, FRotator(80.0f, 0.0f, 0.0f));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Paw%d"), Index), MageVisuals::Sphere,
			FVector(Index < 2 ? 12.0f : -26.0f, Index % 2 ? 14.0f : -14.0f, -25.0f), FVector(0.16f, 0.1f, 0.1f), Skin);
	}
}

void AMageRat::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < RunEnd)
	{
		AddMovementInput(RunDirection);
		return;
	}
	if (!Chase(Target))
	{
		return;
	}

	int32 Pack = 0;
	for (const AMageRat* Other : TActorRange<AMageRat>(GetWorld()))
	{
		Pack += Other != this && Other->IsAlive() && FVector::Dist2D(Other->GetActorLocation(), GetActorLocation()) <= PackRange ? 1 : 0;
	}
	const float Wait = AttackInterval / (1.0f + FrenzyPerRat * FMath::Min(Pack, 3));
	NextAttackTime = Now + Wait;

	// Around the player and a little away, to either side, and back in time for the next bite
	const FVector Away = (GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
	RunDirection = Away.RotateAngleAxis(FMath::RandBool() ? 60.0f : -60.0f, FVector::UpVector);
	RunEnd = Now + Wait * 0.45f;
}

AMageSpiderling::AMageSpiderling()
{
	InitialHealth = 20.0f;
	AttackDamage = 5.0f;
	ExperienceReward = 2;
	LootMultiplier = 0.0f;
	Color = FLinearColor(0.3f, 0.05f, 0.3f);

	// Everything hangs from the mesh, so this makes it smaller as a whole
	GetCapsuleComponent()->InitCapsuleSize(28.0f, 28.0f);
	GetMesh()->SetRelativeScale3D(FVector(28.0f / 45.0f));
}

AMageSpiderQueen::AMageSpiderQueen()
{
	BossName = TEXT("Spider Queen");
	Pet = EMagePetKind::SpiderQueen;
	Minion = AMageSpiderling::StaticClass();
	InitialMoveSpeed = 190.0f;
	SpecialInterval = 4.5f;
	Color = FLinearColor(0.12f, 0.02f, 0.16f);

	GetCapsuleComponent()->InitCapsuleSize(110.0f, 110.0f);
	Body->SetRelativeLocation(FVector(-60.0f, 0.0f, 0.0f));
	Body->SetRelativeScale3D(FVector(1.8f, 1.55f, 1.35f));
	MageVisuals::SetShape(Body, MageVisuals::Sphere);

	const FLinearColor Glow(0.9f, 0.1f, 1.0f);
	AddPart(TEXT("Head"), MageVisuals::Sphere, FVector(45.0f, 0.0f, -20.0f), FVector(0.95f, 0.9f, 0.8f), Color);
	AddPart(TEXT("LeftEye"), MageVisuals::Sphere, FVector(84.0f, -16.0f, -5.0f), FVector(0.2f), Glow);
	AddPart(TEXT("RightEye"), MageVisuals::Sphere, FVector(84.0f, 16.0f, -5.0f), FVector(0.2f), Glow);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Crown%d"), Index), MageVisuals::Cone,
			FVector(45.0f, 0.0f, 25.0f) + FRotator(0.0f, Index * 72.0f, 0.0f).Vector() * 22.0f, FVector(0.16f, 0.16f, 0.4f), Glow);
	}
	ForEachLeg(2.6f, -110.0f, [this](const FString& Name, const FVector& Location, const FRotator& Rotation, const FVector& Size)
	{
		AddPart(*Name, MageVisuals::Cube, Location, Size, FLinearColor(0.2f, 0.06f, 0.24f), Rotation);
	});
}

float AMageSpiderQueen::SpecialAttack(const AMageCharacter* Target)
{
	bSpitNext = !bSpitNext;
	if (bSpitNext)
	{
		return JumpOn(Target);
	}
	ThrowFan(AMageWeb::StaticClass(), Target, 5, 14.0f, 10.0f);
	return 0.6f;
}

AMageWeb::AMageWeb()
{
	Color = FLinearColor(0.85f, 0.85f, 0.95f);
	Mesh->SetRelativeScale3D(FVector(0.45f));
	Light->SetAttenuationRadius(250.0f);
	Movement->InitialSpeed = 800.0f;
	Movement->MaxSpeed = 800.0f;
}

void AMageWeb::HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy)
{
	Super::HitEnemy(Caster, Enemy);
	MageCombat::ApplySlow(Caster, Enemy, 0.5f, 2.0f);
}

AMageMole::AMageMole()
{
	KindName = TEXT("Mole");
	Color = FLinearColor(0.12f, 0.08f, 0.07f);
	NoseColor = FLinearColor(0.9f, 0.35f, 0.4f);
}

AMageCaveZone::AMageCaveZone()
{
	ZoneName = TEXT("Whispering Cave");
	Inhabitants = TEXT("Rats, bats and spiders");
	Tier = 2;
	MaxLevel = 20;
	Enemies.Reset();
	Enemies.Add({ AMageRat::StaticClass(), 4, 4 });
	Enemies.Add({ AMageBat::StaticClass(), 3, 3 });
	Enemies.Add({ AMageSpider::StaticClass(), 3, 1 });
	Animals.Reset();
	Animals.Add({ AMageMole::StaticClass(), 4, 1 });
	Boss = AMageSpiderQueen::StaticClass();

	Exposure = -0.8f;
	Tint = FLinearColor(0.62f, 0.72f, 1.15f);
}
