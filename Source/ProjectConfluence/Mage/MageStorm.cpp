#include "MageStorm.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacterBase.h"
#include "MageEffects.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMageStorm::AMageStorm()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	for (int32 Index = 0; Index < 32; ++Index)
	{
		UStaticMeshComponent* Mark = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Edge%d"), Index));
		Mark->SetupAttachment(RootComponent);
		Mark->SetCastShadow(false);
		MageVisuals::SetShape(Mark, TEXT("/Engine/BasicShapes/Cube"));
		Edge.Add(Mark);
	}
}

void AMageStorm::SetPulses(int32 Count, float Interval)
{
	PulseCount = Count;
	PulseInterval = Interval;
	InitialLifeSpan = Count * Interval + 0.3f;
}

void AMageStorm::AddPieces(int32 Count, const TCHAR* ShapePath, const FVector& Scale)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Piece%d"), Index));
		Piece->SetupAttachment(RootComponent);
		Piece->SetRelativeScale3D(Scale);
		Piece->SetCastShadow(false);
		MageVisuals::SetShape(Piece, ShapePath);
		Pieces.Add(Piece);
	}
}

void AMageStorm::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Edge.Num(); ++Index)
	{
		const FRotator Rotation(0.0f, 360.0f * Index / Edge.Num(), 0.0f);
		Edge[Index]->SetRelativeLocationAndRotation(Rotation.Vector() * Radius, Rotation);
		Edge[Index]->SetRelativeScale3D(FVector(0.1f, 0.8f, 0.08f));
		MageVisuals::SetColor(Edge[Index], Color);
	}
	for (UStaticMeshComponent* Piece : Pieces)
	{
		MageVisuals::SetColor(Piece, Color);
	}
	UpdatePieces(0.0f);

	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(PulseTimer, this, &AMageStorm::Pulse, PulseInterval, true);
	}
}

void AMageStorm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFollowCaster)
	{
		// Done on every machine, so that it does not lag behind the caster
		const AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
		if (Caster && Caster->IsAlive())
		{
			SetActorLocation(Caster->GetActorLocation() - FVector(0.0f, 0.0f, Caster->GetSimpleCollisionHalfHeight()));
		}
		else if (HasAuthority())
		{
			Destroy();
			return;
		}
	}

	// Also on every machine, because its movement is not replicated
	AddActorWorldOffset(GetActorForwardVector() * DriftSpeed * DeltaSeconds);

	UpdatePieces(GetGameTimeSinceCreation() / PulseInterval);
}

void AMageStorm::Pulse()
{
	if (++PulsesDone >= PulseCount)
	{
		GetWorldTimerManager().ClearTimer(PulseTimer);
	}

	AMageCharacterBase* Caster = GetInstigator<AMageCharacterBase>();
	for (AMageCharacterBase* Enemy : MageCombat::FindEnemies(Caster, GetActorLocation(), Radius))
	{
		MageCombat::ApplyDamage(Caster, Enemy, Damage * GetPulseShare(PulsesDone));
	}
}

FVector AMageStorm::GetRandomSpot(int32 Index, int32 Cycle) const
{
	const FRandomStream Random(Index * 7919 + Cycle * 104729);
	const float Angle = Random.FRandRange(0.0f, 360.0f);
	return FRotator(0.0f, Angle, 0.0f).Vector() * Radius * FMath::Sqrt(Random.FRand());
}

AMageMeteorShower::AMageMeteorShower()
{
	SetPulses(5, 0.8f);
	Color = FLinearColor(1.0f, 0.15f, 0.0f);
	AddPieces(16, TEXT("/Engine/BasicShapes/Sphere"), FVector(0.9f));
}

void AMageMeteorShower::UpdatePieces(float Time)
{
	const int32 Cycle = FMath::FloorToInt(Time);
	const float Height = (1.0f - FMath::Frac(Time)) * 450.0f;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		Pieces[Index]->SetRelativeLocation(GetRandomSpot(Index, Cycle) + FVector(-0.8f * Height, 0.0f, Height));
	}
}

AMageDeluge::AMageDeluge()
{
	SetPulses(5, 1.0f);
	Color = FLinearColor(0.02f, 0.25f, 1.0f);
	AddPieces(60, TEXT("/Engine/BasicShapes/Cylinder"), FVector(0.06f, 0.06f, 1.0f));
}

void AMageDeluge::UpdatePieces(float Time)
{
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		// Each drop falls twice per pulse, at its own moment
		const float Fall = Time * 2.0f + static_cast<float>(Index) / Pieces.Num();
		const float Height = (1.0f - FMath::Frac(Fall)) * 700.0f;
		Pieces[Index]->SetRelativeLocation(GetRandomSpot(Index, FMath::FloorToInt(Fall)) + FVector(0.0f, 0.0f, Height));
	}
}

AMageEarthquake::AMageEarthquake()
{
	SetPulses(4, 0.6f);
	Color = FLinearColor(0.25f, 0.12f, 0.04f);
	AddPieces(40, TEXT("/Engine/BasicShapes/Cube"), FVector(0.9f, 0.7f, 0.5f));
}

void AMageEarthquake::UpdatePieces(float Time)
{
	const int32 Cycle = FMath::FloorToInt(Time);
	// Highest right at the pulse
	const float Height = FMath::Abs(FMath::Cos(Time * UE_PI)) * 70.0f - 40.0f;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		const FVector Spot = GetRandomSpot(Index, Cycle);
		Pieces[Index]->SetRelativeLocationAndRotation(Spot + FVector(0.0f, 0.0f, Height), FRotator(20.0f, Spot.X, 15.0f));
	}
}

AMageHurricane::AMageHurricane()
{
	SetPulses(5, 1.0f);
	bFollowCaster = true;
	Color = FLinearColor(0.55f, 1.0f, 0.8f);
	AddPieces(36, TEXT("/Engine/BasicShapes/Cube"), FVector(0.1f, 1.4f, 0.1f));
}

void AMageHurricane::UpdatePieces(float Time)
{
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		// Three circles, the inner ones faster and higher
		const int32 Circle = Index % 3;
		const float Angle = Index * 30.0f + Time * (420.0f - Circle * 110.0f);
		const FRotator Rotation(0.0f, Angle, 0.0f);
		Pieces[Index]->SetRelativeLocationAndRotation(
			Rotation.Vector() * Radius * (0.4f + Circle * 0.28f) + FVector(0.0f, 0.0f, 160.0f - Circle * 50.0f), Rotation);
	}
}

AMageBlizzard::AMageBlizzard()
{
	SetPulses(5, 1.0f);
	Color = FLinearColor(0.75f, 0.95f, 1.0f);
	AddPieces(70, TEXT("/Engine/BasicShapes/Sphere"), FVector(0.16f));
}

void AMageBlizzard::UpdatePieces(float Time)
{
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		// Falls slower than rain and turns around the center
		const float Fall = Time + static_cast<float>(Index) / Pieces.Num();
		const FVector Spot = GetRandomSpot(Index, FMath::FloorToInt(Fall));
		const float Height = (1.0f - FMath::Frac(Fall)) * 500.0f;
		Pieces[Index]->SetRelativeLocation(FRotator(0.0f, FMath::Frac(Fall) * 100.0f, 0.0f).RotateVector(Spot) + FVector(0.0f, 0.0f, Height));
	}
}

AMageSandstorm::AMageSandstorm()
{
	SetPulses(5, 1.0f);
	DriftSpeed = 100.0f;
	Color = FLinearColor(0.6f, 0.3f, 0.06f);
	AddPieces(64, MageVisuals::Sphere, FVector(1.6f, 0.1f, 0.08f));
}

void AMageSandstorm::UpdatePieces(float Time)
{
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		// Streaks of sand at every distance from the center, and some clouds of dust among them
		const bool bCloud = Index % 5 == 0;
		const float Distance = FMath::Sqrt((Index + 0.5f) / Pieces.Num());
		const float Angle = Index * 137.5f + Time * (bCloud ? 70.0f : 260.0f - Distance * 120.0f);
		const float Height = (bCloud ? 25.0f : 40.0f + Index * 37 % 130) + 15.0f * FMath::Sin(Time * 4.0f + Index);
		const FRotator Rotation(0.0f, Angle, 0.0f);
		// The long side follows the turn
		Pieces[Index]->SetRelativeLocationAndRotation(Rotation.Vector() * Radius * Distance + FVector(0.0f, 0.0f, Height), Rotation + FRotator(0.0f, 90.0f, 0.0f));
		Pieces[Index]->SetRelativeScale3D(bCloud ? FVector(1.1f, 0.7f, 0.4f) : FVector(1.6f, 0.1f, 0.08f));
	}
}

namespace
{
	/** Pulses in which crystals fall. The next one is the burst */
	constexpr int32 CrystalFalls = 4;
}

AMageCrystalStorm::AMageCrystalStorm()
{
	SetPulses(CrystalFalls + 1, 0.75f);
	// So that the burst can be seen
	InitialLifeSpan += 0.3f;
	Color = FLinearColor(0.32f, 0.07f, 0.65f);
	AddPieces(56, MageVisuals::Cone, FVector(0.6f, 0.6f, 1.5f));
}

void AMageCrystalStorm::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Pieces.Num(); Index += 3)
	{
		MageVisuals::SetColor(Pieces[Index], FLinearColor(0.62f, 0.38f, 0.95f));
	}
}

float AMageCrystalStorm::GetPulseShare(int32 Pulse) const
{
	return Pulse <= CrystalFalls ? 0.4f / CrystalFalls : 0.6f;
}

void AMageCrystalStorm::UpdatePieces(float Time)
{
	const float Charge = FMath::Clamp(Time - CrystalFalls, 0.0f, 1.0f);
	const float Burst = FMath::Clamp((Time - CrystalFalls - 1.0f) * 1.4f, 0.0f, 1.0f);
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		// Each one falls in its own pulse, and lands right at its hit
		const float Fall = FMath::Min(Time - Index % CrystalFalls, 1.0f);
		const FVector Spot = GetRandomSpot(Index, 0);
		const FRotator Lean(150.0f + Index * 17 % 60, Index * 137.5f, 0.0f);
		const FVector Outwards = Spot.GetSafeNormal2D() * 220.0f + FVector(0.0f, 0.0f, 60.0f + Index * 29 % 160);
		Pieces[Index]->SetVisibility(Fall > 0.0f && Burst < 1.0f);
		Pieces[Index]->SetRelativeLocationAndRotation(Spot + FVector(0.0f, 0.0f, 55.0f + (1.0f - Fall) * 600.0f) + Outwards * Burst, Lean + FRotator(Burst * 400.0f, 0.0f, 0.0f));
		Pieces[Index]->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.5f) * (1.0f + 0.35f * Charge) * (1.0f - Burst));
	}
}
