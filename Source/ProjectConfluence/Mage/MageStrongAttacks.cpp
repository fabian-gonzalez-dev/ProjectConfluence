#include "MageStrongAttacks.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageVisuals.h"

AMageFlameWave::AMageFlameWave()
{
	for (int32 Index = 0; Index < 14; ++Index)
	{
		UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Flame%d"), Index));
		Flame->SetupAttachment(RootComponent);
		Flame->SetCastShadow(false);
		MageVisuals::SetShape(Flame, TEXT("/Engine/BasicShapes/Cone"));
		Flames.Add(Flame);
	}

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
	Light->SetLightColor(FLinearColor(1.0f, 0.35f, 0.0f));
	Light->SetAttenuationRadius(600.0f);
	Light->SetCastShadows(false);
}

void AMageFlameWave::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Flames.Num(); ++Index)
	{
		MageVisuals::SetColor(Flames[Index], Index % 2 ? FLinearColor(1.0f, 0.45f, 0.0f) : FLinearColor(0.9f, 0.08f, 0.0f));
	}
}

void AMageFlameWave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Spacing = HalfWidth * 2.0f / Flames.Num();
	for (int32 Index = 0; Index < Flames.Num(); ++Index)
	{
		// Two rows, the red one behind and taller. Each flame flickers at its own moment
		const bool bFront = Index % 2 != 0;
		const float Height = (bFront ? 1.0f : 1.5f) + 0.3f * FMath::Sin(GetGameTimeSinceCreation() * 25.0f + Index * 2.3f);
		// The engine cone is 100 tall, and the floor is about 55 below
		Flames[Index]->SetRelativeScale3D(FVector(0.7f, 0.7f, Height));
		Flames[Index]->SetRelativeLocation(FVector(bFront ? 30.0f : -25.0f, (Index + 0.5f) * Spacing - HalfWidth, Height * 50.0f - 55.0f));
	}
}

AMageFrostWave::AMageFrostWave()
{
	for (int32 Index = 0; Index < 13; ++Index)
	{
		UStaticMeshComponent* Crystal = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Crystal%d"), Index));
		Crystal->SetupAttachment(RootComponent);
		Crystal->SetCastShadow(false);
		// Leaning forward, each one a little different
		Crystal->SetRelativeRotation(FRotator(-35.0f, (Index % 3 - 1) * 18.0f, 0.0f));
		Crystal->SetRelativeScale3D(FVector(0.45f, 0.45f, Index % 2 ? 1.1f : 1.6f));
		MageVisuals::SetShape(Crystal, TEXT("/Engine/BasicShapes/Cone"));
		Crystals.Add(Crystal);
	}
}

void AMageFrostWave::BeginPlay()
{
	Super::BeginPlay();

	const float Spacing = HalfWidth * 2.0f / Crystals.Num();
	for (int32 Index = 0; Index < Crystals.Num(); ++Index)
	{
		Crystals[Index]->SetRelativeLocation(FVector(Index % 2 ? 25.0f : -20.0f, (Index + 0.5f) * Spacing - HalfWidth, -10.0f));
		MageVisuals::SetColor(Crystals[Index], Index % 2 ? FLinearColor(0.7f, 0.95f, 1.0f) : FLinearColor(0.2f, 0.6f, 0.9f));
	}
}

AMageWaterWave::AMageWaterWave()
{
	// A lying cylinder, half sunk in the floor
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -55.0f), FRotator(0.0f, 0.0f, 90.0f));
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cylinder"));
}

void AMageWaterWave::BeginPlay()
{
	Super::BeginPlay();

	// The engine cylinder has a 50 unit radius and is 100 tall
	Mesh->SetRelativeScale3D(FVector(HalfDepth / 50.0f, 2.0f, HalfWidth / 50.0f));
	MageVisuals::SetColor(Mesh, FLinearColor(0.02f, 0.25f, 1.0f));
}

AMageBoulders::AMageBoulders()
{
	const float Sizes[] = { 1.05f, 0.95f, 1.1f, 0.9f, 1.0f };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Sizes); ++Index)
	{
		UStaticMeshComponent* Boulder = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Boulder%d"), Index));
		Boulder->SetupAttachment(RootComponent);
		// Different starting angles, so that they do not roll as one
		Boulder->SetRelativeRotation(FRotator(70.0f * Index, 0.0f, 0.0f));
		Boulder->SetRelativeScale3D(FVector(Sizes[Index], Sizes[Index] * 0.95f, Sizes[Index] * 0.85f));
		MageVisuals::SetShape(Boulder, TEXT("/Engine/BasicShapes/Sphere"));
		Boulders.Add(Boulder);
	}
}

void AMageBoulders::BeginPlay()
{
	Super::BeginPlay();

	// Side by side, from one end of the wave to the other
	const float Spacing = HalfWidth * 2.0f / Boulders.Num();
	for (int32 Index = 0; Index < Boulders.Num(); ++Index)
	{
		Boulders[Index]->SetRelativeLocation(FVector(Index % 2 ? -20.0f : 20.0f, (Index + 0.5f) * Spacing - HalfWidth, 0.0f));
		MageVisuals::SetColor(Boulders[Index], FLinearColor(0.25f, 0.12f, 0.04f));
	}
}

void AMageBoulders::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	for (UStaticMeshComponent* Boulder : Boulders)
	{
		Boulder->AddLocalRotation(FRotator(-900.0f * DeltaSeconds, 0.0f, 0.0f));
	}
}

AMageGust::AMageGust()
{
	for (int32 Index = 0; Index < 12; ++Index)
	{
		UStaticMeshComponent* Streak = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Streak%d"), Index));
		Streak->SetupAttachment(RootComponent);
		Streak->SetRelativeScale3D(FVector(1.1f, 0.12f, 0.12f));
		Streak->SetCastShadow(false);
		MageVisuals::SetShape(Streak, TEXT("/Engine/BasicShapes/Cube"));
		Streaks.Add(Streak);
	}
}

void AMageGust::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Streak : Streaks)
	{
		MageVisuals::SetColor(Streak, FLinearColor(0.55f, 1.0f, 0.8f));
	}
}

void AMageGust::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Spacing = HalfWidth * 2.0f / Streaks.Num();
	for (int32 Index = 0; Index < Streaks.Num(); ++Index)
	{
		// Each one ripples at its own moment
		const float Phase = GetGameTimeSinceCreation() * 18.0f + Index * 1.9f;
		Streaks[Index]->SetRelativeLocation(FVector(FMath::Cos(Phase) * 40.0f, (Index + 0.5f) * Spacing - HalfWidth, 20.0f + FMath::Sin(Phase) * 40.0f));
	}
}

AMageDune::AMageDune()
{
	for (int32 Index = 0; Index < 9; ++Index)
	{
		UStaticMeshComponent* Mound = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Mound%d"), Index));
		Mound->SetupAttachment(RootComponent);
		Mound->SetCastShadow(false);
		MageVisuals::SetShape(Mound, MageVisuals::Sphere);
		Mounds.Add(Mound);
	}
}

void AMageDune::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Mounds.Num(); ++Index)
	{
		MageVisuals::SetColor(Mounds[Index], Index % 2 ? FLinearColor(0.6f, 0.32f, 0.07f) : FLinearColor(0.45f, 0.22f, 0.04f));
	}
}

void AMageDune::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// As wide as its reach from the beginning: only its height grows. Half sunk in the floor, which is about 55 below
	const float Growth = FMath::Lerp(0.35f, 1.0f, FMath::Clamp(GetGameTimeSinceCreation() / InitialLifeSpan, 0.0f, 1.0f));
	const float Spacing = HalfWidth * 2.0f / Mounds.Num();
	for (int32 Index = 0; Index < Mounds.Num(); ++Index)
	{
		// Higher in the middle, like a crest
		const float Side = (Index + 0.5f) / Mounds.Num() * 2.0f - 1.0f;
		const float Height = (2.8f - 1.5f * Side * Side) * Growth;
		Mounds[Index]->SetRelativeScale3D(FVector(1.5f, 1.1f, Height));
		Mounds[Index]->SetRelativeLocation(FVector(Index % 2 ? 12.0f : -12.0f, Side * (HalfWidth - Spacing * 0.5f), -55.0f));
	}
}
