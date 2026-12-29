#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MageGameMode.generated.h"

/** Prototype rules: dead players come back at a player start, which is in the city. Monsters belong to the hunting zones */
UCLASS()
class AMageGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	AMageGameMode();

	void ScheduleRespawn(AController* Player);

protected:

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float RespawnDelay = 3.0f;

	/** After a respawn, not when joining */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float InvulnerableTime = 2.0f;

private:

	void Respawn(TWeakObjectPtr<AController> Player);
};
