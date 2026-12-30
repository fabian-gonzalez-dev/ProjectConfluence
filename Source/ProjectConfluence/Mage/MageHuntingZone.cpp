#include "MageHuntingZone.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MageAnimals.h"
#include "MageBat.h"
#include "MageBeetle.h"
#include "MageCharacter.h"
#include "MageGoblin.h"
#include "MageKingSlime.h"
#include "MagePortal.h"
#include "MageSlime.h"
#include "TimerManager.h"

AMageHuntingZone::AMageHuntingZone()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Box;

	Enemies.Add({ AMageSlime::StaticClass(), 2, 1 });
	Enemies.Add({ AMageBat::StaticClass(), 3, 3 });
	Enemies.Add({ AMageGoblin::StaticClass(), 1, 1 });
	Enemies.Add({ AMageBeetle::StaticClass(), 1, 1 });
	Animals.Add({ AMageChicken::StaticClass(), 3, 1 });
	Animals.Add({ AMagePig::StaticClass(), 2, 1 });
	Boss = AMageKingSlime::StaticClass();
}

void AMageHuntingZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Box->SetBoxExtent(Extent);
}

void AMageHuntingZone::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AMageHuntingZone::SpawnMissingEnemies, SpawnInterval, true);
	}
}

bool AMageHuntingZone::Contains(const FVector& Location) const
{
	const FVector Offset = (Location - GetActorLocation()).GetAbs();
	return Offset.X <= Extent.X && Offset.Y <= Extent.Y && Offset.Z <= Extent.Z;
}

void AMageHuntingZone::SpawnMissingEnemies()
{
	TArray<const AMageCharacter*> Players;
	for (const AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		if (Player->IsAlive() && Contains(Player->GetActorLocation()))
		{
			Players.Add(Player);
		}
	}

	if (Players.IsEmpty())
	{
		return;
	}

	SpawnBoss();

	Spawned.RemoveAll([](const AMageEnemy* Enemy) { return !IsValid(Enemy) || !Enemy->IsAlive(); });
	SpawnMissing(Enemies, Players);
	SpawnMissing(Animals, Players);
}

void AMageHuntingZone::SpawnMissing(const TArray<FMageEnemySpawn>& Kinds, const TArray<const AMageCharacter*>& Players)
{
	TArray<const FMageEnemySpawn*> Missing;
	for (const FMageEnemySpawn& Spawn : Kinds)
	{
		int32 Alive = 0;
		for (const AMageEnemy* Enemy : Spawned)
		{
			Alive += Enemy->IsA(Spawn.Enemy) ? 1 : 0;
		}

		if (Spawn.Enemy && Alive + Spawn.GroupSize <= Spawn.MaxAlive)
		{
			Missing.Add(&Spawn);
		}
	}

	// At most one group each time, so that they arrive little by little. Chosen at random: going in order,
	// a player who kills the first kind quickly would never see the others
	if (!Missing.IsEmpty())
	{
		SpawnGroup(*Missing[FMath::RandHelper(Missing.Num())], Players[FMath::RandHelper(Players.Num())]->GetActorLocation());
	}
}

AMageEnemy* AMageHuntingZone::SpawnEnemy(TSubclassOf<AMageEnemy> Enemy, const FVector& Floor) const
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	const float HalfHeight = Enemy.GetDefaultObject()->GetSimpleCollisionHalfHeight();
	AMageEnemy* New = GetWorld()->SpawnActor<AMageEnemy>(Enemy, Floor + FVector(0.0f, 0.0f, HalfHeight + 5.0f), FRotator::ZeroRotator, Params);
	if (New)
	{
		New->MaxPlayerLevel = MaxLevel;
	}
	return New;
}

void AMageHuntingZone::SpawnBoss()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (IsValid(LivingBoss) && LivingBoss->IsAlive())
	{
		NextBossTime = Now + BossRespawnTime;
		return;
	}

	// If there is no room there, the next attempt will try another point
	const FVector Place = GetActorLocation() + BossOffset + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(0.0f, 300.0f);
	FVector Floor;
	if (Boss && Now >= NextBossTime && FindSpawnPoint(Place, Floor))
	{
		LivingBoss = SpawnEnemy(Boss, Floor);
		NextBossTime = LivingBoss ? Now + BossRespawnTime : Now;
	}
}

void AMageHuntingZone::SpawnGroup(const FMageEnemySpawn& Spawn, const FVector& Center)
{
	// Some directions may lead out of the zone or onto an obstacle. If none works, the next attempt will try others
	for (int32 Attempt = 0; Attempt < 10; ++Attempt)
	{
		const FVector GroupPoint = Center + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(900.0f, 1400.0f);
		// There has to be room for the whole group
		TArray<FVector> Places;
		for (int32 Index = 0; Index < Spawn.GroupSize; ++Index)
		{
			const FVector Point = GroupPoint + FRotator(0.0f, 360.0f * Index / Spawn.GroupSize, 0.0f).Vector() * (Spawn.GroupSize > 1 ? 90.0f : 0.0f);
			FVector Floor;
			if (FindSpawnPoint(Point, Floor))
			{
				Places.Add(Floor);
			}
		}
		if (Places.Num() < Spawn.GroupSize)
		{
			continue;
		}

		for (const FVector& Floor : Places)
		{
			if (AMageEnemy* Enemy = SpawnEnemy(Spawn.Enemy, Floor))
			{
				Spawned.Add(Enemy);
			}
		}
		return;
	}
}

bool AMageHuntingZone::FindSpawnPoint(const FVector& Point, FVector& OutFloor) const
{
	const FVector AtFloor(Point.X, Point.Y, GetActorLocation().Z);
	if (!Contains(AtFloor))
	{
		return false;
	}

	// Nobody waits at the exit of a portal
	for (const AMagePortal* Portal : TActorRange<AMagePortal>(GetWorld()))
	{
		if (FVector::Dist2D(Portal->GetActorLocation(), AtFloor) < 800.0f)
		{
			return false;
		}
	}

	// On the floor itself, not on top of something
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, AtFloor + FVector(0.0f, 0.0f, Extent.Z), AtFloor - FVector(0.0f, 0.0f, Extent.Z),
		FCollisionObjectQueryParams(ECC_WorldStatic)) || FMath::Abs(Hit.ImpactPoint.Z - AtFloor.Z) > 50.0f)
	{
		return false;
	}

	OutFloor = Hit.ImpactPoint;
	return true;
}
