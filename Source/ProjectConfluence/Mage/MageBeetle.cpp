#include "MageBeetle.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"

AMageBeetle::AMageBeetle()
{
	InitialHealth = 150.0f;
	InitialMoveSpeed = 130.0f;
	AttackDamage = 25.0f;
	ExperienceReward = 30;
	LootMultiplier = 2.0f;
	Color = FLinearColor(0.03f, 0.08f, 0.15f);

	GetCapsuleComponent()->InitCapsuleSize(60.0f, 60.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -15.0f));
	Body->SetRelativeScale3D(FVector(1.5f, 1.2f, 0.85f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));

	Horn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Horn"));
	Horn->SetupAttachment(GetMesh());
	Horn->SetRelativeLocationAndRotation(FVector(85.0f, 0.0f, -10.0f), FRotator(-80.0f, 0.0f, 0.0f));
	Horn->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.6f));
	MageVisuals::SetShape(Horn, TEXT("/Engine/BasicShapes/Cone"));
}

void AMageBeetle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMageBeetle, Phase);
}

void AMageBeetle::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Horn, FLinearColor(0.6f, 0.5f, 0.3f));
	OnRep_Phase();
}

void AMageBeetle::UpdateBehavior(AMageCharacter* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Offset = Target->GetActorLocation() - GetActorLocation();

	switch (Phase)
	{
	case EMageBeetlePhase::Walk:
		AddMovementInput(Offset.GetSafeNormal2D());
		if (Offset.Size2D() <= ChargeRange)
		{
			ChargeDirection = Offset.GetSafeNormal2D();
			SetPhase(EMageBeetlePhase::Aim, AimTime);
		}
		break;

	case EMageBeetlePhase::Aim:
		SetActorRotation(ChargeDirection.Rotation());
		if (Now >= PhaseEnd)
		{
			SetPhase(EMageBeetlePhase::Charge, ChargeTime);
		}
		break;

	case EMageBeetlePhase::Charge:
	{
		AddMovementInput(ChargeDirection);

		bool bHit = false;
		for (AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
		{
			if (Player->IsAlive() && IsTouching(Player))
			{
				bHit = true;
				MageCombat::ApplyDamage(this, Player, AttackDamage * DamageScale);
				MageCombat::Push(Player, ChargeDirection * 700.0f + FVector(0.0f, 0.0f, 250.0f));
			}
		}

		// Also ends against a wall, once it has had time to accelerate
		const bool bBlocked = Now >= PhaseStart + 0.25 && GetVelocity().Size2D() < 100.0f;
		if (bHit || bBlocked || Now >= PhaseEnd)
		{
			SetPhase(EMageBeetlePhase::Rest, RestTime);
		}
		break;
	}

	case EMageBeetlePhase::Rest:
		if (Now >= PhaseEnd)
		{
			SetPhase(EMageBeetlePhase::Walk, 0.0f);
		}
		break;
	}
}

void AMageBeetle::OnTargetLost()
{
	SetPhase(EMageBeetlePhase::Walk, 0.0f);
}

void AMageBeetle::SetPhase(EMageBeetlePhase NewPhase, float Duration)
{
	Phase = NewPhase;
	PhaseStart = GetWorld()->GetTimeSeconds();
	PhaseEnd = PhaseStart + Duration;
	SetSpeedFactor(Phase == EMageBeetlePhase::Charge ? ChargeSpeedFactor : 1.0f);
	OnRep_Phase();
}

void AMageBeetle::OnRep_Phase()
{
	const FLinearColor PhaseColor = Phase == EMageBeetlePhase::Aim ? FLinearColor(1.0f, 0.02f, 0.02f)
		: Phase == EMageBeetlePhase::Charge ? FLinearColor(1.0f, 0.3f, 0.0f)
		: Phase == EMageBeetlePhase::Rest ? FLinearColor(0.35f, 0.4f, 0.45f) : Color;
	MageVisuals::SetColor(Body, PhaseColor);
}
