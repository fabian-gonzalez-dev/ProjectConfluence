#include "MageGeyser.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMageGeyser::AMageGeyser()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = Delay + 0.7f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(RootComponent);
	Ground->SetCastShadow(false);
	MageVisuals::SetShape(Ground, TEXT("/Engine/BasicShapes/Cylinder"));

	// One in the middle and the rest around it
	for (int32 Index = 0; Index < 9; ++Index)
	{
		UStaticMeshComponent* Jet = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Jet%d"), Index));
		Jet->SetupAttachment(RootComponent);
		Jet->SetCastShadow(false);
		MageVisuals::SetShape(Jet, TEXT("/Engine/BasicShapes/Cylinder"));
		Jets.Add(Jet);
	}
}

void AMageGeyser::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Ground, FLinearColor(0.01f, 0.1f, 0.5f));
	for (UStaticMeshComponent* Jet : Jets)
	{
		MageVisuals::SetColor(Jet, FLinearColor(0.1f, 0.45f, 1.0f));
	}
	UpdateVisuals();

	if (HasAuthority())
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AMageGeyser::Burst, Delay, false);
	}
}

void AMageGeyser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateVisuals();
}

void AMageGeyser::Burst()
{
	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, Damage);
	}
}

void AMageGeyser::UpdateVisuals()
{
	const float Time = GetGameTimeSinceCreation();

	// Grows as a warning. The engine cylinder has a 50 unit radius and is 100 tall
	const float Spread = Radius * FMath::Clamp(Time / Delay, 0.1f, 1.0f);
	Ground->SetRelativeScale3D(FVector(Spread / 50.0f, Spread / 50.0f, 0.03f));

	const float Progress = (Time - Delay) / (InitialLifeSpan - Delay);
	for (int32 Index = 0; Index < Jets.Num(); ++Index)
	{
		const bool bCenter = Index == 0;
		const float Height = FMath::Max(FMath::Sin(Progress * UE_PI) * (bCenter ? 350.0f : 200.0f), 1.0f);
		const float Width = bCenter ? 1.6f : 0.8f;
		Jets[Index]->SetVisibility(Progress > 0.0f);
		Jets[Index]->SetRelativeScale3D(FVector(Width, Width, Height / 100.0f));
		Jets[Index]->SetRelativeLocation(FRotator(0.0f, Index * 45.0f, 0.0f).Vector() * (bCenter ? 0.0f : Radius * 0.65f)
			+ FVector(0.0f, 0.0f, Height * 0.5f));
	}
}
