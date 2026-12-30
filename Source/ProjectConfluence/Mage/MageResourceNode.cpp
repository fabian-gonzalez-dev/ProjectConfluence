#include "MageResourceNode.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "MageAnimals.h"
#include "MageCharacter.h"
#include "MageItems.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere");
	const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder");
	const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone");
}

AMageResourceNode::AMageResourceNode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AMageResourceNode::AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale, const FLinearColor& Color,
	const FRotator& Rotation)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(RootComponent);
	Part->SetRelativeLocationAndRotation(Location, Rotation);
	Part->SetRelativeScale3D(Scale);
	MageVisuals::SetShape(Part, Shape);
	Parts.Add(Part);
	Colors.Add(Color);
	return Part;
}

void AMageResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AMageResourceNode, Tier, COND_InitialOnly);
	DOREPLIFETIME(AMageResourceNode, Harvests);
}

void AMageResourceNode::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < Parts.Num() && Index < Colors.Num(); ++Index)
	{
		MageVisuals::SetColor(Parts[Index], Colors[Index]);
	}
}

void AMageResourceNode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateLook();
}

void AMageResourceNode::UpdateLook()
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const AMageCharacter* Player = Viewer && Viewer->IsLocalController() ? Viewer->GetPawn<AMageCharacter>() : nullptr;
	const bool bFull = !Player || IsReadyFor(Player);
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		Parts[Index]->SetVisibility(bFull || (Index == 0 && !bLeavesNothing));
	}
}

bool AMageResourceNode::IsInReach(const AActor* Player) const
{
	return FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) <= Reach;
}

bool AMageResourceNode::IsReadyFor(const AMageCharacter* Player) const
{
	const AMagePlayerState* State = Player->GetPlayerState<AMagePlayerState>();
	const FMageHarvest* Harvest = Harvests.FindByPredicate([State](const FMageHarvest& Each) { return Each.Player == State; });
	return State && (!Harvest || Player->GetServerTime() >= Harvest->ReadyTime);
}

bool AMageResourceNode::Gather(const AMageCharacter* Player, float Roll)
{
	AMagePlayerState* State = Player->GetPlayerState<AMagePlayerState>();
	if (!HasAuthority() || !State || !IsReadyFor(Player))
	{
		return false;
	}

	const bool bExtra = Roll < MageResources::GetExtraChance(State->GetTrade(GetTrade()).Level);
	FMageItem Found = FMageItem::MakeStack(Resource, Tier, MageResources::GatheredAmount + (bExtra ? 1 : 0));
	if (!State->AddItem(Found))
	{
		// The extra one may be what does not fit
		Found.Amount = MageResources::GatheredAmount;
		if (!State->AddItem(Found))
		{
			return false;
		}
	}

	// Also forgets those who left
	Harvests.RemoveAll([State](const FMageHarvest& Each) { return !IsValid(Each.Player) || Each.Player == State; });
	FMageHarvest& Harvest = Harvests.AddDefaulted_GetRef();
	Harvest.Player = State;
	Harvest.ReadyTime = Player->GetServerTime() + RegrowTime;
	ForceNetUpdate();

	State->AddTradeExperience(GetTrade(), MageResources::GatheringExperience);
	if (AMagePlayerController* Owned = Player->GetController<AMagePlayerController>())
	{
		Owned->ClientItemFound(Found);
	}
	return true;
}

AMageOreVein::AMageOreVein()
{
	Label = TEXT("Ore Vein");
	Resource = EMageResource::Ore;

	const FLinearColor Copper(0.9f, 0.3f, 0.08f);
	AddPart(TEXT("Rock"), Sphere, FVector(0.0f, 0.0f, 25.0f), FVector(1.4f, 1.2f, 1.0f), FLinearColor(0.16f, 0.16f, 0.19f))->SetCollisionProfileName(TEXT("BlockAll"));
	AddPart(TEXT("Crystal0"), Cone, FVector(-5.0f, 5.0f, 90.0f), FVector(0.35f, 0.35f, 0.7f), Copper);
	AddPart(TEXT("Crystal1"), Cone, FVector(-40.0f, -25.0f, 70.0f), FVector(0.28f, 0.28f, 0.55f), Copper, FRotator(35.0f, 0.0f, -25.0f));
	AddPart(TEXT("Crystal2"), Cone, FVector(-30.0f, 40.0f, 62.0f), FVector(0.25f, 0.25f, 0.5f), Copper, FRotator(25.0f, 0.0f, 40.0f));
	AddPart(TEXT("Crystal3"), Cone, FVector(40.0f, -15.0f, 70.0f), FVector(0.28f, 0.28f, 0.5f), Copper, FRotator(-35.0f, 0.0f, -15.0f));
}

AMageTree::AMageTree()
{
	Label = TEXT("Tree");
	Resource = EMageResource::Wood;

	const FLinearColor Bark(0.55f, 0.35f, 0.18f);
	const FLinearColor Leaves(0.55f, 0.6f, 0.08f);
	AddPart(TEXT("Stump"), Cylinder, FVector(0.0f, 0.0f, 20.0f), FVector(0.7f, 0.7f, 0.4f), Bark)->SetCollisionProfileName(TEXT("BlockAll"));
	AddPart(TEXT("Trunk"), Cylinder, FVector(0.0f, 0.0f, 100.0f), FVector(0.5f, 0.5f, 1.6f), Bark);
	AddPart(TEXT("Leaves0"), Cone, FVector(0.0f, 0.0f, 220.0f), FVector(2.2f, 2.2f, 1.6f), Leaves);
	AddPart(TEXT("Leaves1"), Cone, FVector(0.0f, 0.0f, 300.0f), FVector(1.6f, 1.6f, 1.4f), Leaves);
}

AMageFiberPlant::AMageFiberPlant()
{
	Label = TEXT("Fiber Plant");
	Resource = EMageResource::Fiber;

	AddPart(TEXT("Grass"), Cylinder, FVector(0.0f, 0.0f, 3.0f), FVector(0.9f, 0.9f, 0.06f), FLinearColor(0.12f, 0.3f, 0.05f));
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FVector Out = FRotator(0.0f, 72.0f * Index, 0.0f).Vector() * 26.0f;
		AddPart(*FString::Printf(TEXT("Stem%d"), Index), Cylinder, Out + FVector(0.0f, 0.0f, 40.0f), FVector(0.05f, 0.05f, 0.8f), FLinearColor(0.3f, 0.6f, 0.1f));
		AddPart(*FString::Printf(TEXT("Tuft%d"), Index), Sphere, Out + FVector(0.0f, 0.0f, 85.0f), FVector(0.24f, 0.24f, 0.3f), FLinearColor(0.95f, 0.95f, 0.85f));
	}
}

AMageCarcass::AMageCarcass()
{
	Resource = EMageResource::Hide;
	bLeavesNothing = true;
	InitialLifeSpan = 60.0f;
	// Longer than it lasts
	RegrowTime = 1000.0f;

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Leg(Cylinder);
	LegShape = Leg.Object;
}

void AMageCarcass::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AMageCarcass, Animal, COND_InitialOnly);
}

void AMageCarcass::BeginPlay()
{
	Super::BeginPlay();

	if (!Animal)
	{
		return;
	}
	const AMageAnimal* Alive = Animal.GetDefaultObject();
	Label = TEXT("Dead ") + Alive->GetKindName();

	const auto AddCopy = [this](UStaticMesh* Mesh, UMaterialInterface* Material, const FTransform& Place, const FLinearColor& Color)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0, Material);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeTransform(Place);
		Part->RegisterComponent();
		// Paler than when it was alive
		MageVisuals::SetColor(Part, FMath::Lerp(Color, FLinearColor(0.25f, 0.22f, 0.2f), 0.45f));
		Parts.Add(Part);
	};

	// The engine shapes measure 100, so half of its width is how high its middle is when lying on its side
	const TArray<const UStaticMeshComponent*> Pieces = Alive->GetPieces();
	const FVector Size = Pieces[0]->GetRelativeScale3D() * 100.0;
	const FTransform OnItsSide(FRotator(0.0f, 0.0f, 90.0f), FVector(0.0f, 0.0f, Size.Y * 0.5));
	for (const UStaticMeshComponent* Piece : Pieces)
	{
		AddCopy(Piece->GetStaticMesh(), Piece->GetMaterial(0), Piece->GetRelativeTransform() * OnItsSide, Alive->GetPartColor(Piece));
	}

	// Its stiff legs, which cannot be seen while it walks
	for (const double Side : { -1.0, 1.0 })
	{
		for (const double Height : { 0.3, 0.7 })
		{
			AddCopy(LegShape, Pieces[0]->GetMaterial(0), FTransform(FRotator(0.0f, 0.0f, 90.0f),
				FVector(Size.X * 0.25 * Side, Size.Z * 0.6, Size.Y * Height), FVector(Size.X * 0.001, Size.X * 0.001, Size.Z * 0.006)), Alive->GetPartColor(Pieces[0]));
		}
	}
}
