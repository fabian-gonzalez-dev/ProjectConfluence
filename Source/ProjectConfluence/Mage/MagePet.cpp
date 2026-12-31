#include "MagePet.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageEnemy.h"
#include "MageLoot.h"
#include "MagePets.h"
#include "MagePlayerState.h"
#include "MageVisuals.h"
#include "Net/UnrealNetwork.h"

AMagePet::AMagePet()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Figure = CreateDefaultSubobject<USceneComponent>(TEXT("Figure"));
	Figure->SetupAttachment(RootComponent);

	Shown = EMagePetKind::Count;
}

AMagePet* AMagePet::Create(AMagePlayerState* Master)
{
	const APawn* Leader = Master->GetPawn();
	const FTransform Transform(Leader ? Leader->GetActorLocation() : FVector::ZeroVector);
	AMagePet* Pet = Master->GetWorld()->SpawnActorDeferred<AMagePet>(StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Pet->Master = Master;
	Pet->FinishSpawning(Transform);
	return Pet;
}

void AMagePet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMagePet, Master);
}

void AMagePet::TakeShape(EMagePetKind Kind)
{
	Shown = Kind;
	for (UStaticMeshComponent* Part : Parts)
	{
		Part->DestroyComponent();
	}
	Parts.Reset();

	const TSubclassOf<AMageEnemy> MonsterClass = MagePets::GetMonster(Kind);
	if (!MonsterClass)
	{
		return;
	}

	const AMageEnemy* Monster = MonsterClass.GetDefaultObject();
	const float Scale = Radius / Monster->GetSimpleCollisionRadius();
	// A monster is placed by its center, and the pet by its feet
	const FTransform Shrink(FQuat::Identity, FVector(0.0f, 0.0f, Monster->GetSimpleCollisionHalfHeight() * Scale), FVector(Scale));
	TInlineComponentArray<UStaticMeshComponent*> Originals(Monster);
	for (const UStaticMeshComponent* Original : Originals)
	{
		FTransform Place = Original->GetRelativeTransform();
		for (const USceneComponent* Parent = Original->GetAttachParent(); Parent && Parent != Monster->GetRootComponent(); Parent = Parent->GetAttachParent())
		{
			Place *= Parent->GetRelativeTransform();
		}

		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Original->GetStaticMesh());
		Part->SetMaterial(0, Original->GetMaterial(0));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetupAttachment(Figure);
		Part->SetRelativeTransform(Place * Shrink);
		Part->RegisterComponent();
		MageVisuals::SetColor(Part, Monster->GetPartColor(Original));
		Parts.Add(Part);
	}
}

void AMagePet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && !IsValid(Master))
	{
		// Its player left
		Destroy();
		return;
	}

	if (Master && Master->GetPet() != Shown)
	{
		TakeShape(Master->GetPet());
	}

	const AMageCharacter* Leader = Master ? Master->GetPawn<AMageCharacter>() : nullptr;
	if (!Leader)
	{
		return;
	}

	// Next to its owner, unless there is something to bring
	const FVector Feet = Leader->GetActorLocation() - FVector(0.0f, 0.0f, Leader->GetSimpleCollisionHalfHeight());
	AMageLoot* Loot = Leader->IsAlive() ? FindLoot(Leader) : nullptr;
	const FVector Goal = Loot ? Loot->GetActorLocation() : Feet + Leader->GetActorRotation().RotateVector(FVector(-70.0f, 90.0f, 0.0f));

	const FVector Before = GetActorLocation();
	// Portals and respawns
	const bool bFar = FVector::Dist(Before, Feet) > PickupRange * 1.5f;
	const FVector After = bFar ? Goal : FMath::VInterpConstantTo(Before, Goal, DeltaSeconds, Speed);
	SetActorLocation(After);
	if (const FVector Step = After - Before; Step.Size2D() > 1.0f)
	{
		SetActorRotation(FRotator(0.0f, Step.ToOrientationRotator().Yaw, 0.0f));
	}
	Figure->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f + 25.0f * FMath::Abs(FMath::Sin(GetGameTimeSinceCreation() * 6.0f))));

	if (HasAuthority() && Loot && FVector::Dist(After, Goal) < 20.0f)
	{
		Loot->Collect();
	}
}

AMageLoot* AMagePet::FindLoot(const APawn* Leader) const
{
	AMageLoot* Closest = nullptr;
	double ClosestDistance = PickupRange;
	// Only the server and its owner know about the bag, the filter and the pieces. To everyone else it just follows
	const bool bHasSpace = Master->HasSpace();
	for (AMageLoot* Loot : TActorRange<AMageLoot>(GetWorld()))
	{
		// On a client only the pieces of the local player exist, and their owner may still be on its way
		const bool bMine = HasAuthority() ? Loot->GetOwner() == Master->GetOwner() : Leader->IsLocallyControlled();
		// Ingredients have no rarity and take no room
		const bool bWanted = Loot->IsFood() || (bHasSpace && Loot->GetItem().Rarity >= Master->GetPetFilter());
		if (bMine && bWanted && FVector::Dist2D(Loot->GetActorLocation(), Leader->GetActorLocation()) < PickupRange)
		{
			if (const double Distance = FVector::Dist(Loot->GetActorLocation(), GetActorLocation()); !Closest || Distance < ClosestDistance)
			{
				Closest = Loot;
				ClosestDistance = Distance;
			}
		}
	}
	return Closest;
}
