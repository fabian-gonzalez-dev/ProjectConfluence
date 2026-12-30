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
		MageCombat::ApplyDamage(Caster, Enemy, Damage / PulseCount);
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
