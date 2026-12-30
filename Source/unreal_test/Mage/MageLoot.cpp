#include "MageLoot.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "MageCharacter.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"

AMageLoot::AMageLoot()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	InitialLifeSpan = 60.0f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	Mesh->SetRelativeScale3D(FVector(0.35f));
	MageVisuals::SetShape(Mesh, TEXT("/Engine/BasicShapes/Cube"));

	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(RootComponent);
	Beam->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
	Beam->SetRelativeScale3D(FVector(0.05f, 0.05f, 2.6f));
	Beam->SetCastShadow(false);
	MageVisuals::SetShape(Beam, TEXT("/Engine/BasicShapes/Cylinder"));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	Light->SetAttenuationRadius(300.0f);
	Light->SetCastShadows(false);
}

AMageLoot* AMageLoot::Drop(APlayerController* Player, const FMageItem& Item, const FVector& Location)
{
	return Drop(Player, Item, EMageFood::Count, Location);
}

AMageLoot* AMageLoot::Drop(APlayerController* Player, EMageFood Food, const FVector& Location)
{
	return Drop(Player, FMageItem(), Food, Location);
}

FString AMageLoot::GetLabel() const
{
	return IsFood() ? MageFood::GetName(Food) : MageItems::GetSlotName(Item.Slot);
}

FLinearColor AMageLoot::GetColor() const
{
	return IsFood() ? MageFood::GetColor() : MageItems::GetColor(Item.Rarity);
}

AMageLoot* AMageLoot::Drop(APlayerController* Player, const FMageItem& Item, EMageFood Food, const FVector& Location)
{
	const FTransform Transform(Location);
	AMageLoot* Loot = Player->GetWorld()->SpawnActorDeferred<AMageLoot>(StaticClass(), Transform, Player, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Loot->Item = Item;
	Loot->Food = Food;
	Loot->FinishSpawning(Transform);
	return Loot;
}

void AMageLoot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AMageLoot, Item, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AMageLoot, Food, COND_InitialOnly);
}

bool AMageLoot::IsForLocalPlayer() const
{
	// On a client only its own pieces exist
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	return !HasAuthority() || (Player && Player->IsLocalController());
}

void AMageLoot::BeginPlay()
{
	Super::BeginPlay();

	const FLinearColor Color = GetColor();
	MageVisuals::SetColor(Mesh, Color);
	MageVisuals::SetColor(Beam, Color);
	Light->SetLightColor(Color);
	RootComponent->SetVisibility(IsForLocalPlayer(), true);
}

void AMageLoot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Mesh->AddLocalRotation(FRotator(0.0f, 120.0f * DeltaSeconds, 0.0f));
}

void AMageLoot::PickUp()
{
	AMagePlayerController* Player = Cast<AMagePlayerController>(GetOwner());
	const AMageCharacter* Body = Player ? Player->GetPawn<AMageCharacter>() : nullptr;
	if (!Body || !Body->IsAlive())
	{
		return;
	}
	if (FVector::Dist2D(Body->GetActorLocation(), GetActorLocation()) > PickupRange)
	{
		Player->ClientWarn(TEXT("Too far away"));
		return;
	}
	if (!Collect())
	{
		// Stays here in case there is room later
		Player->ClientWarn(TEXT("The bag is full"));
	}
}

bool AMageLoot::Collect()
{
	AMagePlayerController* Player = Cast<AMagePlayerController>(GetOwner());
	AMagePlayerState* State = Player ? Player->GetPlayerState<AMagePlayerState>() : nullptr;
	if (!State || !(IsFood() ? State->AddFood(Food, 1) : State->AddItem(Item)))
	{
		return false;
	}

	if (IsFood())
	{
		Player->ClientFoodFound(Food);
	}
	else
	{
		Player->ClientItemFound(Item);
	}
	Destroy();
	return true;
}
