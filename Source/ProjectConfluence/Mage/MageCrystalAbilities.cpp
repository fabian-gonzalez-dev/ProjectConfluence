#include "MageCrystalAbilities.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageStorm.h"
#include "MageVisuals.h"

namespace
{
	const FLinearColor Deep(0.32f, 0.07f, 0.65f);
	const FLinearColor Pale(0.62f, 0.38f, 0.95f);

	/** Turns the tip of a cone from up to ahead */
	const FRotator Ahead(-90.0f, 0.0f, 0.0f);
}

AMageStuckShard::AMageStuckShard()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 0.45f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Shard = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Shard%d"), Index));
		Shard->SetupAttachment(RootComponent);
		Shard->SetCastShadow(false);
		// The one that was thrown, and smaller ones that open around it
		Shard->SetRelativeRotation(Index == 0 ? Ahead : FRotator(60.0f, Index * 120.0f, 0.0f));
		MageVisuals::SetShape(Shard, MageVisuals::Cone);
		Shards.Add(Shard);
	}
}

void AMageStuckShard::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Shards.Num(); ++Index)
	{
		MageVisuals::SetColor(Shards[Index], Index == 0 ? Deep : Pale);
	}
	Tick(0.0f);
}

void AMageStuckShard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Whole for the first half, and then it shrinks
	const float Size = FMath::Clamp(2.0f - 2.0f * GetGameTimeSinceCreation() / InitialLifeSpan, 0.01f, 1.0f);
	for (int32 Index = 0; Index < Shards.Num(); ++Index)
	{
		Shards[Index]->SetRelativeScale3D((Index == 0 ? FVector(0.25f, 0.25f, 0.9f) : FVector(0.14f, 0.14f, 0.55f)) * Size);
	}
}

AMageShard::AMageShard()
{
	Color = Deep;
	MageVisuals::SetShape(Mesh, MageVisuals::Cone);
	Mesh->SetRelativeRotation(Ahead);
	Mesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.9f));
	Movement->InitialSpeed = 2600.0f;
	Movement->MaxSpeed = 2600.0f;
	// Same reach as the other projectiles
	InitialLifeSpan = 1.2f;
	Remains = AMageStuckShard::StaticClass();
}

AMageCrystalRow::AMageCrystalRow()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 0.55f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 Index = 0; Index < 7; ++Index)
	{
		UStaticMeshComponent* Crystal = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Crystal%d"), Index));
		Crystal->SetupAttachment(RootComponent);
		Crystal->SetCastShadow(false);
		Crystal->SetRelativeRotation(FRotator(-20.0f, 0.0f, Index % 2 ? 12.0f : -12.0f));
		MageVisuals::SetShape(Crystal, MageVisuals::Cone);
		Crystals.Add(Crystal);
	}
}

void AMageCrystalRow::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Crystals.Num(); ++Index)
	{
		MageVisuals::SetColor(Crystals[Index], Index % 2 ? Pale : Deep);
		// Until the first tick, which knows the width
		Crystals[Index]->SetRelativeScale3D(FVector(0.01f));
	}
}

void AMageCrystalRow::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Comes out at once, and sinks little by little
	const float Time = GetGameTimeSinceCreation();
	const float Growth = FMath::Clamp(FMath::Min(Time / 0.07f, (InitialLifeSpan - Time) / 0.3f), 0.01f, 1.0f);
	const float Spacing = HalfWidth * 2.0f / Crystals.Num();
	for (int32 Index = 0; Index < Crystals.Num(); ++Index)
	{
		const float Height = (Index % 2 ? 1.2f : 1.8f) * Growth;
		Crystals[Index]->SetRelativeScale3D(FVector(0.55f, 0.55f, Height));
		Crystals[Index]->SetRelativeLocation(FVector(Index % 2 ? 30.0f : -10.0f, (Index + 0.5f) * Spacing - HalfWidth, -55.0f + Height * 45.0f));
	}
}

void AMagePrism::BeginPlay()
{
	Super::BeginPlay();

	Start = GetActorLocation();
}

void AMagePrism::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsNetMode(NM_DedicatedServer))
	{
		return;
	}

	// More than one per frame if the frame rate is low, so that no gaps are left
	constexpr float RowSpacing = 110.0f;
	const float Way = FVector::Dist2D(Start, GetActorLocation());
	for (; RowsDone * RowSpacing <= Way; ++RowsDone)
	{
		AMageCrystalRow* Row = GetWorld()->SpawnActor<AMageCrystalRow>(Start + GetActorForwardVector() * RowsDone * RowSpacing, GetActorRotation());
		Row->HalfWidth = HalfWidth;
	}
}

AMageShatter::AMageShatter()
{
	Delay = 1.0f;
	InitialLifeSpan = Delay + 0.5f;

	for (UStaticMeshComponent* Crystal : Jets)
	{
		MageVisuals::SetShape(Crystal, MageVisuals::Cone);
	}
	for (int32 Index = 0; Index < 24; ++Index)
	{
		UStaticMeshComponent* Splinter = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Splinter%d"), Index));
		Splinter->SetupAttachment(RootComponent);
		Splinter->SetCastShadow(false);
		MageVisuals::SetShape(Splinter, MageVisuals::Cone);
		Splinters.Add(Splinter);
	}
}

void AMageShatter::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Ground, FLinearColor(0.08f, 0.02f, 0.16f));
	for (int32 Index = 0; Index < Jets.Num(); ++Index)
	{
		MageVisuals::SetColor(Jets[Index], Index % 2 ? Pale : Deep);
	}
	for (int32 Index = 0; Index < Splinters.Num(); ++Index)
	{
		MageVisuals::SetColor(Splinters[Index], Index % 2 ? Pale : Deep);
	}
}

void AMageShatter::UpdateVisuals()
{
	const float Time = GetGameTimeSinceCreation();
	const float Growth = FMath::Clamp(Time / Delay, 0.05f, 1.0f);
	const float Burst = FMath::Clamp((Time - Delay) / (InitialLifeSpan - Delay), 0.0f, 1.0f);
	const bool bBurst = Time >= Delay;

	// The whole reach is marked early, because there is time to walk out of it
	const float Spread = Radius * FMath::Clamp(Growth * 4.0f, 0.1f, 1.0f);
	Ground->SetRelativeScale3D(FVector(Spread / 50.0f, Spread / 50.0f, 0.03f));

	for (int32 Index = 0; Index < Jets.Num(); ++Index)
	{
		// A tall one in the middle, and the rest leaning outwards around it
		const bool bCenter = Index == 0;
		const float Height = (bCenter ? 3.2f : 1.3f + Index % 3 * 0.35f) * Growth;
		const float Width = (bCenter ? 1.3f : 0.6f) * Growth;
		const FRotator Rotation(bCenter ? 0.0f : -30.0f, Index * 45.0f, 0.0f);
		Jets[Index]->SetVisibility(!bBurst);
		Jets[Index]->SetRelativeScale3D(FVector(Width, Width, Height));
		Jets[Index]->SetRelativeLocationAndRotation(Rotation.Quaternion().GetUpVector() * Height * 45.0f
			+ FRotator(0.0f, Index * 45.0f, 0.0f).Vector() * (bCenter ? 0.0f : 60.0f * Growth), Rotation);
	}
	for (int32 Index = 0; Index < Splinters.Num(); ++Index)
	{
		// Fast at first, up to the edge of the reach
		const FRotator Direction(8.0f + Index % 3 * 18.0f, Index * 360.0f / Splinters.Num(), 0.0f);
		Splinters[Index]->SetVisibility(bBurst);
		Splinters[Index]->SetRelativeLocationAndRotation(Direction.Vector() * Radius * FMath::Sqrt(Burst) + FVector(0.0f, 0.0f, 40.0f),
			Direction.Quaternion() * Ahead.Quaternion());
		Splinters[Index]->SetRelativeScale3D(FVector(0.35f, 0.35f, 1.3f) * FMath::Max(1.0f - Burst * Burst, 0.01f));
	}
}

UMageShardAbility::UMageShardAbility()
{
	ProjectileClass = AMageShard::StaticClass();
}

void UMagePrismAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMagePrism>(Caster, GetLaunchTransform(Caster, AimPoint));
}

void UMageShatterAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageShatter>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageCrystalStormAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageCrystalStorm>(Caster, FTransform(FindFloor(AimPoint)));
}
