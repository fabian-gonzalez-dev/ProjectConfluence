#include "MageStation.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageHUD.h"
#include "MageVisuals.h"

namespace
{
	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube");
	const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder");
	const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone");
}

AMageStation::AMageStation()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	AddPart(TEXT("Base"), Cylinder, FVector(0.0f, 0.0f, 10.0f), FVector(3.0f, 3.0f, 0.2f), FLinearColor(0.12f, 0.12f, 0.15f));

	// Like a fire, which most of them have
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(-10.0f, 0.0f, 110.0f));
	Light->SetLightColor(FLinearColor(1.0f, 0.5f, 0.15f));
	Light->SetAttenuationRadius(500.0f);
	Light->SetCastShadows(false);
}

void AMageStation::AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(RootComponent);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(Scale);
	MageVisuals::SetShape(Part, Shape);
	Parts.Add(Part);
	Colors.Add(Color);
}

void AMageStation::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Parts.Num() && Index < Colors.Num(); ++Index)
	{
		MageVisuals::SetColor(Parts[Index], Colors[Index]);
	}
}

bool AMageStation::IsInReach(const AActor* Player) const
{
	return FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) <= Reach;
}

AMageCraftingStation::AMageCraftingStation()
{
	Label = TEXT("Crafting Station");
	Panel = EMagePanel::Fusion;

	AddPart(TEXT("Foot"), Cube, FVector(-60.0f, 0.0f, 45.0f), FVector(0.35f, 0.4f, 0.5f), FLinearColor(0.2f, 0.1f, 0.05f));
	AddPart(TEXT("Anvil"), Cube, FVector(-60.0f, 0.0f, 85.0f), FVector(0.45f, 1.1f, 0.3f), FLinearColor(0.08f, 0.08f, 0.1f));
	AddPart(TEXT("Furnace"), Cube, FVector(70.0f, 0.0f, 95.0f), FVector(0.9f, 1.3f, 1.5f), FLinearColor(0.3f, 0.18f, 0.14f));
	AddPart(TEXT("Fire"), Cube, FVector(23.0f, 0.0f, 65.0f), FVector(0.05f, 0.7f, 0.5f), FLinearColor(1.0f, 0.35f, 0.03f));
}

AMageStashStation::AMageStashStation()
{
	Label = TEXT("Stash");
	Panel = EMagePanel::Stash;

	const FLinearColor Wood(0.3f, 0.14f, 0.05f);
	const FLinearColor Gold(0.8f, 0.5f, 0.1f);
	AddPart(TEXT("Chest"), Cube, FVector(0.0f, 0.0f, 55.0f), FVector(0.9f, 1.6f, 0.7f), Wood);
	AddPart(TEXT("Lid"), Cube, FVector(0.0f, 0.0f, 104.0f), FVector(1.0f, 1.7f, 0.24f), FLinearColor(0.2f, 0.09f, 0.03f));
	AddPart(TEXT("LeftBand"), Cube, FVector(0.0f, -50.0f, 69.0f), FVector(1.04f, 0.14f, 0.98f), Gold);
	AddPart(TEXT("RightBand"), Cube, FVector(0.0f, 50.0f, 69.0f), FVector(1.04f, 0.14f, 0.98f), Gold);
	AddPart(TEXT("Lock"), Cube, FVector(-50.0f, 0.0f, 88.0f), FVector(0.1f, 0.26f, 0.3f), Gold);
}

AMageCookingStation::AMageCookingStation()
{
	Label = TEXT("Cooking Station");
	Panel = EMagePanel::Cooking;

	AddPart(TEXT("Fire"), Cone, FVector(-40.0f, -30.0f, 40.0f), FVector(0.8f, 0.8f, 0.5f), FLinearColor(1.0f, 0.35f, 0.03f));
	AddPart(TEXT("Pot"), Cylinder, FVector(-40.0f, -30.0f, 85.0f), FVector(0.9f, 0.9f, 0.5f), FLinearColor(0.05f, 0.05f, 0.06f));
	AddPart(TEXT("Soup"), Cylinder, FVector(-40.0f, -30.0f, 109.0f), FVector(0.75f, 0.75f, 0.04f), FLinearColor(0.7f, 0.25f, 0.05f));
	AddPart(TEXT("Table"), Cube, FVector(70.0f, 20.0f, 55.0f), FVector(0.7f, 1.6f, 0.7f), FLinearColor(0.3f, 0.15f, 0.06f));
	AddPart(TEXT("Meat"), Cylinder, FVector(70.0f, 45.0f, 97.0f), FVector(0.35f, 0.35f, 0.12f), FLinearColor(0.6f, 0.08f, 0.06f));
}
