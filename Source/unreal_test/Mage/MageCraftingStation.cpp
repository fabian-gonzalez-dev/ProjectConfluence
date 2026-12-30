#include "MageCraftingStation.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageVisuals.h"

AMageCraftingStation::AMageCraftingStation()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	auto AddPart = [this](const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		MageVisuals::SetShape(Part, Shape);
		return Part;
	};
	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube");
	Base = AddPart(TEXT("Base"), TEXT("/Engine/BasicShapes/Cylinder"), FVector(0.0f, 0.0f, 10.0f), FVector(3.0f, 3.0f, 0.2f));
	Foot = AddPart(TEXT("Foot"), Cube, FVector(-60.0f, 0.0f, 45.0f), FVector(0.35f, 0.4f, 0.5f));
	Anvil = AddPart(TEXT("Anvil"), Cube, FVector(-60.0f, 0.0f, 85.0f), FVector(0.45f, 1.1f, 0.3f));
	Furnace = AddPart(TEXT("Furnace"), Cube, FVector(70.0f, 0.0f, 95.0f), FVector(0.9f, 1.3f, 1.5f));
	Fire = AddPart(TEXT("Fire"), Cube, FVector(23.0f, 0.0f, 65.0f), FVector(0.05f, 0.7f, 0.5f));

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(-10.0f, 0.0f, 110.0f));
	Light->SetLightColor(FLinearColor(1.0f, 0.5f, 0.15f));
	Light->SetAttenuationRadius(500.0f);
	Light->SetCastShadows(false);
}

void AMageCraftingStation::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Base, FLinearColor(0.12f, 0.12f, 0.15f));
	MageVisuals::SetColor(Foot, FLinearColor(0.2f, 0.1f, 0.05f));
	MageVisuals::SetColor(Anvil, FLinearColor(0.08f, 0.08f, 0.1f));
	MageVisuals::SetColor(Furnace, FLinearColor(0.3f, 0.18f, 0.14f));
	MageVisuals::SetColor(Fire, FLinearColor(1.0f, 0.35f, 0.03f));
}

bool AMageCraftingStation::IsNear(const AMageCharacter* Player)
{
	for (const AMageCraftingStation* Station : TActorRange<AMageCraftingStation>(Player->GetWorld()))
	{
		if (FVector::Dist2D(Station->GetActorLocation(), Player->GetActorLocation()) <= Station->Reach)
		{
			return true;
		}
	}
	return false;
}
