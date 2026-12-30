#include "MageAltar.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageVisuals.h"

AMageAltar::AMageAltar()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(RootComponent);
	Base->SetRelativeLocation(FVector(0.0f, 0.0f, 15.0f));
	Base->SetRelativeScale3D(FVector(2.6f, 2.6f, 0.3f));
	MageVisuals::SetShape(Base, TEXT("/Engine/BasicShapes/Cylinder"));

	Table = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Table"));
	Table->SetupAttachment(RootComponent);
	Table->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	Table->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.9f));
	MageVisuals::SetShape(Table, TEXT("/Engine/BasicShapes/Cylinder"));

	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Crystal = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Crystal%d"), Index));
		Crystal->SetupAttachment(RootComponent);
		Crystal->SetRelativeLocation(FRotator(0.0f, 45.0f + Index * 90.0f, 0.0f).Vector() * 100.0f + FVector(0.0f, 0.0f, 75.0f));
		Crystal->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.9f));
		MageVisuals::SetShape(Crystal, TEXT("/Engine/BasicShapes/Cone"));
		Crystals.Add(Crystal);
	}

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	Light->SetLightColor(FLinearColor(0.5f, 0.7f, 1.0f));
	Light->SetAttenuationRadius(600.0f);
	Light->SetCastShadows(false);
}

void AMageAltar::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Base, FLinearColor(0.12f, 0.12f, 0.15f));
	MageVisuals::SetColor(Table, FLinearColor(0.3f, 0.3f, 0.35f));
	for (int32 Index = 0; Index < Crystals.Num(); ++Index)
	{
		MageVisuals::SetColor(Crystals[Index], MageClasses::GetInfo(static_cast<EMageClass>(Index)).Color);
	}
}

bool AMageAltar::IsInReach(const AActor* Player) const
{
	return FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) <= Reach;
}

const AMageAltar* AMageAltar::FindNear(const AMageCharacter* Player)
{
	for (const AMageAltar* Altar : TActorRange<AMageAltar>(Player->GetWorld()))
	{
		if (Altar->IsInReach(Player))
		{
			return Altar;
		}
	}
	return nullptr;
}
