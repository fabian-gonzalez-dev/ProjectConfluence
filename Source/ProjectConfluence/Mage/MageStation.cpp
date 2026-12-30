#include "MageStation.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageHUD.h"
#include "MageVisuals.h"

AMageStation::AMageStation()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	AddPart(TEXT("Base"), MageVisuals::Cylinder, FVector(0.0f, 0.0f, 10.0f), FVector(3.0f, 3.0f, 0.2f), FLinearColor(0.12f, 0.12f, 0.15f));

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
	Panel = EMagePanel::Upgrade;

	AddPart(TEXT("Foot"), MageVisuals::Cube, FVector(-60.0f, 0.0f, 45.0f), FVector(0.35f, 0.4f, 0.5f), FLinearColor(0.2f, 0.1f, 0.05f));
	AddPart(TEXT("Anvil"), MageVisuals::Cube, FVector(-60.0f, 0.0f, 85.0f), FVector(0.45f, 1.1f, 0.3f), FLinearColor(0.08f, 0.08f, 0.1f));
	AddPart(TEXT("Furnace"), MageVisuals::Cube, FVector(70.0f, 0.0f, 95.0f), FVector(0.9f, 1.3f, 1.5f), FLinearColor(0.3f, 0.18f, 0.14f));
	AddPart(TEXT("Fire"), MageVisuals::Cube, FVector(23.0f, 0.0f, 65.0f), FVector(0.05f, 0.7f, 0.5f), FLinearColor(1.0f, 0.35f, 0.03f));
}

AMageStashStation::AMageStashStation()
{
	Label = TEXT("Stash");
	Panel = EMagePanel::Stash;

	const FLinearColor Wood(0.3f, 0.14f, 0.05f);
	const FLinearColor Gold(0.8f, 0.5f, 0.1f);
	AddPart(TEXT("Chest"), MageVisuals::Cube, FVector(0.0f, 0.0f, 55.0f), FVector(0.9f, 1.6f, 0.7f), Wood);
	AddPart(TEXT("Lid"), MageVisuals::Cube, FVector(0.0f, 0.0f, 104.0f), FVector(1.0f, 1.7f, 0.24f), FLinearColor(0.2f, 0.09f, 0.03f));
	AddPart(TEXT("LeftBand"), MageVisuals::Cube, FVector(0.0f, -50.0f, 69.0f), FVector(1.04f, 0.14f, 0.98f), Gold);
	AddPart(TEXT("RightBand"), MageVisuals::Cube, FVector(0.0f, 50.0f, 69.0f), FVector(1.04f, 0.14f, 0.98f), Gold);
	AddPart(TEXT("Lock"), MageVisuals::Cube, FVector(-50.0f, 0.0f, 88.0f), FVector(0.1f, 0.26f, 0.3f), Gold);
}

AMageSmelter::AMageSmelter()
{
	Label = TEXT("Smelter");
	Panel = EMagePanel::Smelting;

	const FLinearColor Brick(0.3f, 0.12f, 0.08f);
	AddPart(TEXT("Furnace"), MageVisuals::Cylinder, FVector(30.0f, 0.0f, 80.0f), FVector(1.5f, 1.5f, 1.2f), Brick);
	AddPart(TEXT("Chimney"), MageVisuals::Cylinder, FVector(30.0f, 0.0f, 190.0f), FVector(0.6f, 0.6f, 1.2f), Brick);
	AddPart(TEXT("Fire"), MageVisuals::Cube, FVector(-42.0f, 0.0f, 60.0f), FVector(0.12f, 0.6f, 0.5f), FLinearColor(1.0f, 0.35f, 0.03f));
	AddPart(TEXT("Ingot0"), MageVisuals::Cube, FVector(-85.0f, -40.0f, 28.0f), FVector(0.25f, 0.5f, 0.15f), FLinearColor(1.0f, 0.45f, 0.15f));
	AddPart(TEXT("Ingot1"), MageVisuals::Cube, FVector(-85.0f, 25.0f, 28.0f), FVector(0.25f, 0.5f, 0.15f), FLinearColor(1.0f, 0.45f, 0.15f));
}

AMageWoodshop::AMageWoodshop()
{
	Label = TEXT("Woodshop");
	Panel = EMagePanel::Woodworking;

	const FLinearColor Wood(0.3f, 0.15f, 0.06f);
	const FLinearColor Plank(0.7f, 0.42f, 0.18f);
	AddPart(TEXT("Bench"), MageVisuals::Cube, FVector(30.0f, 0.0f, 50.0f), FVector(0.8f, 2.0f, 0.6f), Wood);
	AddPart(TEXT("Log"), MageVisuals::Cube, FVector(30.0f, -45.0f, 95.0f), FVector(0.35f, 0.9f, 0.3f), Plank);
	AddPart(TEXT("Saw"), MageVisuals::Cube, FVector(30.0f, 25.0f, 110.0f), FVector(0.7f, 0.04f, 0.6f), FLinearColor(0.6f, 0.6f, 0.65f));
	AddPart(TEXT("Plank0"), MageVisuals::Cube, FVector(-70.0f, 0.0f, 26.0f), FVector(0.4f, 1.6f, 0.1f), Plank);
	AddPart(TEXT("Plank1"), MageVisuals::Cube, FVector(-65.0f, 8.0f, 38.0f), FVector(0.4f, 1.6f, 0.1f), Plank);
}

AMageLoom::AMageLoom()
{
	Label = TEXT("Loom");
	Panel = EMagePanel::Weaving;

	const FLinearColor Wood(0.3f, 0.15f, 0.06f);
	AddPart(TEXT("LeftPost"), MageVisuals::Cube, FVector(20.0f, -80.0f, 100.0f), FVector(0.15f, 0.15f, 1.8f), Wood);
	AddPart(TEXT("RightPost"), MageVisuals::Cube, FVector(20.0f, 80.0f, 100.0f), FVector(0.15f, 0.15f, 1.8f), Wood);
	AddPart(TEXT("TopBeam"), MageVisuals::Cube, FVector(20.0f, 0.0f, 185.0f), FVector(0.18f, 1.8f, 0.15f), Wood);
	AddPart(TEXT("Cloth"), MageVisuals::Cube, FVector(20.0f, 0.0f, 115.0f), FVector(0.05f, 1.3f, 1.3f), FLinearColor(0.35f, 0.55f, 0.85f));
	AddPart(TEXT("Roll"), MageVisuals::Cube, FVector(-60.0f, 0.0f, 35.0f), FVector(0.4f, 1.2f, 0.3f), FLinearColor(0.85f, 0.85f, 0.75f));
}

AMageTannery::AMageTannery()
{
	Label = TEXT("Tannery");
	Panel = EMagePanel::Leatherworking;

	const FLinearColor Wood(0.3f, 0.15f, 0.06f);
	AddPart(TEXT("LeftPost"), MageVisuals::Cube, FVector(40.0f, -75.0f, 95.0f), FVector(0.12f, 0.12f, 1.7f), Wood);
	AddPart(TEXT("RightPost"), MageVisuals::Cube, FVector(40.0f, 75.0f, 95.0f), FVector(0.12f, 0.12f, 1.7f), Wood);
	AddPart(TEXT("Beam"), MageVisuals::Cube, FVector(40.0f, 0.0f, 172.0f), FVector(0.12f, 1.7f, 0.12f), Wood);
	AddPart(TEXT("Hide"), MageVisuals::Cube, FVector(38.0f, 0.0f, 105.0f), FVector(0.05f, 1.1f, 1.1f), FLinearColor(0.5f, 0.22f, 0.08f));
	AddPart(TEXT("Vat"), MageVisuals::Cylinder, FVector(-55.0f, 0.0f, 45.0f), FVector(0.9f, 0.9f, 0.6f), Wood);
	AddPart(TEXT("Water"), MageVisuals::Cylinder, FVector(-55.0f, 0.0f, 76.0f), FVector(0.78f, 0.78f, 0.03f), FLinearColor(0.25f, 0.12f, 0.04f));
}

AMageShop::AMageShop()
{
	Label = TEXT("Shop");
	Panel = EMagePanel::Shop;

	const FLinearColor Wood(0.3f, 0.15f, 0.06f);
	const FLinearColor Gold(1.0f, 0.6f, 0.08f);
	AddPart(TEXT("Counter"), MageVisuals::Cube, FVector(-35.0f, 0.0f, 55.0f), FVector(0.7f, 2.0f, 0.7f), Wood);
	AddPart(TEXT("LeftPost"), MageVisuals::Cube, FVector(60.0f, -90.0f, 110.0f), FVector(0.12f, 0.12f, 2.0f), Wood);
	AddPart(TEXT("RightPost"), MageVisuals::Cube, FVector(60.0f, 90.0f, 110.0f), FVector(0.12f, 0.12f, 2.0f), Wood);
	// Behind the counter, so that what is on it can be seen from above
	for (int32 Index = 0; Index < 5; ++Index)
	{
		AddPart(*FString::Printf(TEXT("Awning%d"), Index), MageVisuals::Cube, FVector(60.0f, (Index - 2) * 44.0f, 214.0f), FVector(1.0f, 0.44f, 0.1f),
			Index % 2 == 0 ? FLinearColor(0.7f, 0.05f, 0.04f) : FLinearColor(0.9f, 0.85f, 0.75f));
	}
	AddPart(TEXT("Chicken"), MageVisuals::Cylinder, FVector(-35.0f, -60.0f, 96.0f), FVector(0.4f, 0.4f, 0.14f), FLinearColor(0.8f, 0.4f, 0.1f));
	AddPart(TEXT("Meat"), MageVisuals::Cylinder, FVector(-35.0f, -10.0f, 96.0f), FVector(0.35f, 0.35f, 0.12f), FLinearColor(0.4f, 0.1f, 0.05f));
	AddPart(TEXT("Coins0"), MageVisuals::Cylinder, FVector(-45.0f, 45.0f, 98.0f), FVector(0.2f, 0.2f, 0.16f), Gold);
	AddPart(TEXT("Coins1"), MageVisuals::Cylinder, FVector(-30.0f, 70.0f, 95.0f), FVector(0.2f, 0.2f, 0.1f), Gold);
}

AMageCookingStation::AMageCookingStation()
{
	Label = TEXT("Cooking Station");
	Panel = EMagePanel::Cooking;

	AddPart(TEXT("Fire"), MageVisuals::Cone, FVector(-40.0f, -30.0f, 40.0f), FVector(0.8f, 0.8f, 0.5f), FLinearColor(1.0f, 0.35f, 0.03f));
	AddPart(TEXT("Pot"), MageVisuals::Cylinder, FVector(-40.0f, -30.0f, 85.0f), FVector(0.9f, 0.9f, 0.5f), FLinearColor(0.05f, 0.05f, 0.06f));
	AddPart(TEXT("Soup"), MageVisuals::Cylinder, FVector(-40.0f, -30.0f, 109.0f), FVector(0.75f, 0.75f, 0.04f), FLinearColor(0.7f, 0.25f, 0.05f));
	AddPart(TEXT("Table"), MageVisuals::Cube, FVector(70.0f, 20.0f, 55.0f), FVector(0.7f, 1.6f, 0.7f), FLinearColor(0.3f, 0.15f, 0.06f));
	AddPart(TEXT("Meat"), MageVisuals::Cylinder, FVector(70.0f, 45.0f, 97.0f), FVector(0.35f, 0.35f, 0.12f), FLinearColor(0.6f, 0.08f, 0.06f));
}
