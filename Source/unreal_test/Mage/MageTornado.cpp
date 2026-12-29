#include "MageTornado.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMageTornado::AMageTornado()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = 3.0f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(RootComponent);
	Ground->SetCastShadow(false);
	MageVisuals::SetShape(Ground, TEXT("/Engine/BasicShapes/Cylinder"));

	for (int32 Index = 0; Index < 7; ++Index)
	{
		UStaticMeshComponent* Ring = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Ring%d"), Index));
		Ring->SetupAttachment(RootComponent);
		const float Width = 0.6f + Index * 0.35f;
		Ring->SetRelativeScale3D(FVector(Width, Width, 0.12f));
		MageVisuals::SetShape(Ring, TEXT("/Engine/BasicShapes/Cylinder"));
		Rings.Add(Ring);
	}
}

void AMageTornado::BeginPlay()
{
	Super::BeginPlay();

	// The engine cylinder has a 50 unit radius
	Ground->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, 0.02f));
	MageVisuals::SetColor(Ground, FLinearColor(0.25f, 0.5f, 0.4f));
	for (UStaticMeshComponent* Ring : Rings)
	{
		MageVisuals::SetColor(Ring, FLinearColor(0.55f, 1.0f, 0.8f));
	}

	if (HasAuthority())
	{
		HitEnemies();
		GetWorldTimerManager().SetTimer(DamageTimer, this, &AMageTornado::HitEnemies, DamageInterval, true);
	}
}

void AMageTornado::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetGameTimeSinceCreation();
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		const float Angle = Time * 12.0f + Index * 0.9f;
		Rings[Index]->SetRelativeLocation(FVector(FMath::Cos(Angle) * 25.0f, FMath::Sin(Angle) * 25.0f, 20.0f + Index * 40.0f));
	}

	if (HasAuthority())
	{
		for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(GetInstigator<AMageCharacterBase>(), GetActorLocation(), Radius))
		{
			MageCombat::Pull(Enemy, GetActorLocation(), PullSpeed * DeltaSeconds);
		}
	}
}

void AMageTornado::HitEnemies()
{
	if (++DamagesDone >= DamageCount)
	{
		GetWorldTimerManager().ClearTimer(DamageTimer);
	}

	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, TotalDamage / DamageCount);
		// If they kept walking, those that touch each other would block the pull and escape together
		MageCombat::ApplyRoot(Caster, Enemy, DamageInterval + 0.1f);
	}
}
