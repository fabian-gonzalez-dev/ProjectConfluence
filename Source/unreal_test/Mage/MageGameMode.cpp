#include "MageGameMode.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageHUD.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "TimerManager.h"

AMageGameMode::AMageGameMode()
{
	DefaultPawnClass = AMageCharacter::StaticClass();
	PlayerControllerClass = AMagePlayerController::StaticClass();
	PlayerStateClass = AMagePlayerState::StaticClass();
	HUDClass = AMageHUD::StaticClass();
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
