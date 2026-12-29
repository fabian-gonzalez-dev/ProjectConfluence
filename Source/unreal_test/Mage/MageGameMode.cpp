#include "MageGameMode.h"
#include "EngineUtils.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageHUD.h"
#include "MagePlayerController.h"
#include "MageSlime.h"
#include "TimerManager.h"

AMageGameMode::AMageGameMode()
{
	DefaultPawnClass = AMageCharacter::StaticClass();
	PlayerControllerClass = AMagePlayerController::StaticClass();
	HUDClass = AMageHUD::StaticClass();
}

void AMageGameMode::BeginPlay()
{
	Super::BeginPlay();

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &AMageGameMode::SpawnMissingSlime, SlimeSpawnInterval, true);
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

void AMageGameMode::SpawnMissingSlime()
{
	int32 Alive = 0;
	for (const AMageSlime* Slime : TActorRange<AMageSlime>(GetWorld()))
	{
		Alive += Slime->IsAlive() ? 1 : 0;
	}

	TArray<const AMageCharacter*> Players;
	for (const AMageCharacter* Player : TActorRange<AMageCharacter>(GetWorld()))
	{
		if (Player->IsAlive())
		{
			Players.Add(Player);
		}
	}

	if (Alive >= SlimeCount || Players.IsEmpty())
	{
		return;
	}

	const FVector Center = Players[FMath::RandHelper(Players.Num())]->GetActorLocation();
	const FVector Point = Center + FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector() * FMath::FRandRange(900.0f, 1400.0f);

	// Skipped if there is no floor there. The next attempt will pick another point
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Point + FVector(0.0f, 0.0f, 300.0f), Point - FVector(0.0f, 0.0f, 1000.0f),
		FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	GetWorld()->SpawnActor<AMageSlime>(Floor.ImpactPoint + FVector(0.0f, 0.0f, 50.0f), FRotator::ZeroRotator, Params);
}
