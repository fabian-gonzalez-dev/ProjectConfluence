#include "MageGameMode.h"
#include "EngineUtils.h"
#include "MageBat.h"
#include "MageBeetle.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageGoblin.h"
#include "MageHUD.h"
#include "MagePlayerController.h"
#include "MageSlime.h"
#include "TimerManager.h"

AMageGameMode::AMageGameMode()
{
	DefaultPawnClass = AMageCharacter::StaticClass();
	PlayerControllerClass = AMagePlayerController::StaticClass();
	HUDClass = AMageHUD::StaticClass();

	Enemies.Add({ AMageSlime::StaticClass(), 2, 1 });
	Enemies.Add({ AMageBat::StaticClass(), 3, 3 });
	Enemies.Add({ AMageGoblin::StaticClass(), 1, 1 });
	Enemies.Add({ AMageBeetle::StaticClass(), 1, 1 });
}

void AMageGameMode::BeginPlay()
{
	Super::BeginPlay();

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &AMageGameMode::SpawnMissingEnemies, EnemySpawnInterval, true);
}

void AMageGameMode::ScheduleRespawn(AController* Player)
{
	if (Player)
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer,
			FTimerDelegate::CreateUObject(this, &AMageGameMode::Respawn, MakeWeakObjectPtr(Player)), RespawnDelay, false);
	}
}

void AMageGameMode::Respawn(TWeakObjectPtr<AController> Player)
{
	// The player may have left in the meantime
	if (!Player.IsValid())
	{
		return;
	}

	if (APawn* OldBody = Player->GetPawn())
	{
		Player->UnPossess();
		OldBody->Destroy();
	}
	RestartPlayer(Player.Get());
	MageCombat::ApplyInvulnerability(Player->GetPawn<AMageCharacter>(), InvulnerableTime);
}

void AMageGameMode::SpawnMissingEnemies()
{
	TArray<const AMageCharacter*> Players;
	for (const AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		if (Player->IsAlive())
		{
			Players.Add(Player);
		}
	}

	if (Players.IsEmpty())
	{
		return;
	}

	// At most one group each time, so that they arrive little by little
	for (const FMageEnemySpawn& Spawn : Enemies)
	{
		int32 Alive = 0;
		for (const AMageEnemy* Enemy : TActorRange<AMageEnemy>(GetWorld(), Spawn.Enemy))
		{
			Alive += Enemy->IsAlive() ? 1 : 0;
		}

		if (Alive + Spawn.GroupSize <= Spawn.MaxAlive)
		{
			SpawnGroup(Spawn, Players[FMath::RandHelper(Players.Num())]->GetActorLocation());
			return;
		}
	}
}

void AMageGameMode::SpawnGroup(const FMageEnemySpawn& Spawn, const FVector& Center)
{
	const FVector GroupPoint = Center + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(900.0f, 1400.0f);
	for (int32 Index = 0; Index < Spawn.GroupSize; ++Index)
	{
		const FVector Point = GroupPoint + FRotator(0.0f, 360.0f * Index / Spawn.GroupSize, 0.0f).Vector() * (Spawn.GroupSize > 1 ? 90.0f : 0.0f);

		// Skipped if there is no floor there. The next attempt will pick another point
		FHitResult Floor;
		if (!GetWorld()->LineTraceSingleByObjectType(Floor, Point + FVector(0.0f, 0.0f, 300.0f), Point - FVector(0.0f, 0.0f, 1000.0f),
			FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			continue;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		const float HalfHeight = Spawn.Enemy.GetDefaultObject()->GetSimpleCollisionHalfHeight();
		GetWorld()->SpawnActor<AMageEnemy>(Spawn.Enemy, Floor.ImpactPoint + FVector(0.0f, 0.0f, HalfHeight + 5.0f), FRotator::ZeroRotator, Params);
	}
}
