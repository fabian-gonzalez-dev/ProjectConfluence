#include "MageSandAbilities.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "MageCharacterBase.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"
#include "MageVisuals.h"

AMageDust::AMageDust()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = 0.45f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 Index = 0; Index < 7; ++Index)
	{
		UStaticMeshComponent* Puff = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Puff%d"), Index));
		Puff->SetupAttachment(RootComponent);
		Puff->SetCastShadow(false);
		MageVisuals::SetShape(Puff, MageVisuals::Sphere);
		Puffs.Add(Puff);
	}
}

void AMageDust::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Puffs.Num(); ++Index)
	{
		MageVisuals::SetColor(Puffs[Index], Index % 2 ? FLinearColor(0.6f, 0.32f, 0.07f) : FLinearColor(0.4f, 0.2f, 0.04f));
	}
	Tick(0.0f);
}

void AMageDust::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// They spread out while they fade away
	const float Time = FMath::Clamp(GetGameTimeSinceCreation() / InitialLifeSpan, 0.0f, 1.0f);
	for (int32 Index = 0; Index < Puffs.Num(); ++Index)
	{
		const FVector Direction = FRotator(20.0f + Index % 3 * 25.0f, Index * 360.0f / Puffs.Num(), 0.0f).Vector();
		Puffs[Index]->SetRelativeLocation(Direction * (15.0f + 65.0f * FMath::Sqrt(Time)));
		Puffs[Index]->SetRelativeScale3D(FVector(0.4f * (1.0f - Time * 0.95f)));
	}
}

AMageSandShot::AMageSandShot()
{
	Color = FLinearColor(0.6f, 0.32f, 0.07f);
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.32f, 0.26f));
	Movement->InitialSpeed = 2600.0f;
	Movement->MaxSpeed = 2600.0f;
	// Same reach as the other projectiles
	InitialLifeSpan = 1.2f;
	Remains = AMageDust::StaticClass();
}

AMageSinkhole::AMageSinkhole()
{
	DamageCount = 4;
	InitialLifeSpan = 2.0f;

	for (int32 Index = 0; Index < 16; ++Index)
	{
		UStaticMeshComponent* Clump = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Clump%d"), Index));
		Clump->SetupAttachment(RootComponent);
		Clump->SetCastShadow(false);
		MageVisuals::SetShape(Clump, MageVisuals::Sphere);
		Clumps.Add(Clump);
	}
}

void AMageSinkhole::BeginPlay()
{
	Super::BeginPlay();

	const FLinearColor Sand(0.42f, 0.22f, 0.05f);
	MageVisuals::SetColor(Ground, Sand);
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		// Smaller and darker towards the center, so that it looks deep over a flat floor
		const float Inside = static_cast<float>(Index + 1) / Rings.Num();
		const float Width = Radius / 50.0f * (1.0f - Inside * 0.85f);
		Rings[Index]->SetRelativeScale3D(FVector(Width, Width, 0.02f));
		Rings[Index]->SetCastShadow(false);
		MageVisuals::SetColor(Rings[Index], FMath::Lerp(Sand, FLinearColor(0.04f, 0.02f, 0.01f), Inside));
	}
	for (UStaticMeshComponent* Clump : Clumps)
	{
		MageVisuals::SetColor(Clump, FLinearColor(0.65f, 0.36f, 0.09f));
	}
}

void AMageSinkhole::UpdatePieces(float Time)
{
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		const float Angle = Time * 7.0f - Index * 0.8f;
		Rings[Index]->SetRelativeLocation(FVector(FMath::Cos(Angle) * 14.0f, FMath::Sin(Angle) * 14.0f, 2.0f + Index * 1.5f));
	}
	for (int32 Index = 0; Index < Clumps.Num(); ++Index)
	{
		// Each one at its own moment, faster as it gets closer
		const float Way = FMath::Frac(Time * 0.9f + static_cast<float>(Index) / Clumps.Num());
		const FRotator Rotation(0.0f, Index * 137.0f + Way * Way * 420.0f, 0.0f);
		Clumps[Index]->SetRelativeLocation(Rotation.Vector() * Radius * (1.0f - Way * 0.9f) + FVector(0.0f, 0.0f, 18.0f));
		Clumps[Index]->SetRelativeScale3D(FVector(0.4f, 0.4f, 0.3f) * (1.0f - Way * 0.7f));
	}
}

UMageSandShotAbility::UMageSandShotAbility()
{
	ProjectileClass = AMageSandShot::StaticClass();
}

void UMageDuneAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageDune>(Caster, GetLaunchTransform(Caster, AimPoint));
}

void UMageSinkholeAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageSinkhole>(Caster, FTransform(FindFloor(AimPoint)));
}

void UMageSandstormAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageSandstorm>(Caster, FTransform(GetLaunchTransform(Caster, AimPoint).GetRotation(), FindFloor(AimPoint)));
}
