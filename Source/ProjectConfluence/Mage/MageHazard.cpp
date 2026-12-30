#include "MageHazard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AMageHazard::AMageHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Area = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Area"));
	Area->SetupAttachment(RootComponent);
	Area->SetCastShadow(false);
	MageVisuals::SetShape(Area, MageVisuals::Cylinder);
}

void AMageHazard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AMageHazard, Radius, COND_InitialOnly);
}

void AMageHazard::Leave(TSubclassOf<AMageHazard> Kind, AMageCharacterBase* From, const FVector& Point, float DamagePerSecond, float Radius)
{
	const FTransform Transform(Point);
	AMageHazard* Hazard = From->GetWorld()->SpawnActorDeferred<AMageHazard>(Kind, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Hazard->DamagePerSecond = DamagePerSecond;
	Hazard->Radius = Radius;
	Hazard->FinishSpawning(Transform);
}

void AMageHazard::AddPuffs(int32 Count, const TCHAR* Shape)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UStaticMeshComponent* Puff = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Puff%d"), Index));
		Puff->SetupAttachment(RootComponent);
		Puff->SetCastShadow(false);
		MageVisuals::SetShape(Puff, Shape);
		Puffs.Add(Puff);
	}
}

void AMageHazard::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Area, GroundColor);
	for (UStaticMeshComponent* Puff : Puffs)
	{
		MageVisuals::SetColor(Puff, PuffColor);
	}
	// So that it is not seen at its full size for a frame
	Tick(0.0f);

	if (HasAuthority())
	{
		SetLifeSpan(Delay + Duration);
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AMageHazard::HurtPlayers, 0.2f, true, Delay);
	}
}

void AMageHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetGameTimeSinceCreation();
	const float Growth = FMath::Clamp(Time / Delay, 0.05f, 1.0f);
	// The engine cylinder has a 50 unit radius
	Area->SetRelativeScale3D(FVector(Radius / 50.0f * Growth, Radius / 50.0f * Growth, 0.02f));

	for (int32 Index = 0; Index < Puffs.Num(); ++Index)
	{
		// Spread evenly over the area, each one going up and shrinking at its own moment
		const float Out = Radius * 0.85f * FMath::Sqrt((Index + 0.5f) / Puffs.Num()) * Growth;
		const float Rise = FMath::Frac(Time * 0.9f + Index * 0.37f);
		const FVector Place = FRotator(0.0f, Index * 137.5f, 0.0f).Vector() * Out;
		Puffs[Index]->SetRelativeLocation(Place + FVector(0.0f, 0.0f, 10.0f + PuffHeight * Rise));
		Puffs[Index]->SetRelativeScale3D(PuffScale * Growth * (1.0f - 0.7f * Rise));
	}
}

void AMageHazard::HurtPlayers()
{
	for (AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		const FVector Offset = Player->GetActorLocation() - GetActorLocation();
		if (Player->IsAlive() && Offset.Size2D() <= Radius && FMath::Abs(Offset.Z) <= 200.0f)
		{
			// Does not add up when reapplied, and goes on for a moment after leaving
			MageCombat::ApplyBurn(nullptr, Player, DamagePerSecond, 1.05f);
		}
	}
}

AMageFlames::AMageFlames()
{
	GroundColor = FLinearColor(0.9f, 0.12f, 0.0f);
	PuffColor = FLinearColor(1.0f, 0.4f, 0.02f);
	PuffScale = FVector(0.35f, 0.35f, 0.6f);
	PuffHeight = 35.0f;
	AddPuffs(4, MageVisuals::Cone);
}

AMageSpores::AMageSpores()
{
	Delay = 0.8f;
	Duration = 4.0f;
	GroundColor = FLinearColor(0.22f, 0.08f, 0.3f);
	PuffColor = FLinearColor(0.55f, 0.25f, 0.7f);
	PuffScale = FVector(0.5f);
	PuffHeight = 130.0f;
	AddPuffs(14, MageVisuals::Sphere);
}
