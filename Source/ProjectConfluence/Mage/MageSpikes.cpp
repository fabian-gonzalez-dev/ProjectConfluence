#include "MageSpikes.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"

AMageSpikes::AMageSpikes()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	InitialLifeSpan = 0.8f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(RootComponent);
	Ground->SetCastShadow(false);
	MageVisuals::SetShape(Ground, TEXT("/Engine/BasicShapes/Cylinder"));

	for (int32 Index = 0; Index < 12; ++Index)
	{
		UStaticMeshComponent* Rock = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Rock%d"), Index));
		Rock->SetupAttachment(RootComponent);
		Rock->SetRelativeRotation(FRotator(20.0f, Index * 30.0f, 0.0f));
		Rock->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.2f));
		MageVisuals::SetShape(Rock, TEXT("/Engine/BasicShapes/Cone"));
		Rocks.Add(Rock);
	}
}

AMageIceBurst::AMageIceBurst()
{
	GroundColor = FLinearColor(0.5f, 0.8f, 1.0f);
	SpikeColor = FLinearColor(0.2f, 0.6f, 0.9f);
}

void AMageSpikes::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Ground, GroundColor);
	for (UStaticMeshComponent* Rock : Rocks)
	{
		MageVisuals::SetColor(Rock, SpikeColor);
	}
	UpdateVisuals();

	if (HasAuthority())
	{
		AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
		for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
		{
			MageCombat::ApplyDamage(Caster, Enemy, Damage);
		}
	}
}

void AMageSpikes::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateVisuals();
}

void AMageSpikes::UpdateVisuals()
{
	const float Time = GetGameTimeSinceCreation();

	// Reaches full size early on, since the damage is immediate. The engine cylinder has a 50 unit radius
	const float Spread = Radius * FMath::Clamp(Time / 0.15f, 0.1f, 1.0f);
	Ground->SetRelativeScale3D(FVector(Spread / 50.0f, Spread / 50.0f, 0.03f));

	const float Height = FMath::Min3(Time / 0.15f, (InitialLifeSpan - Time) / 0.3f, 1.0f) * 100.0f - 60.0f;
	for (int32 Index = 0; Index < Rocks.Num(); ++Index)
	{
		const FVector Direction = FRotator(0.0f, Index * 30.0f, 0.0f).Vector();
		Rocks[Index]->SetRelativeLocation(Direction * Spread * (Index % 2 ? 0.9f : 0.55f) + FVector(0.0f, 0.0f, Height));
	}
}
