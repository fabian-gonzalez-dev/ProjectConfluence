#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MageGameMode.generated.h"

class AMageSlime;

/** Prototype rules: respawns dead players and keeps a few slimes around them */
UCLASS()
class AMageGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	AMageGameMode();

	void ScheduleRespawn(AController* Player);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float RespawnDelay = 3.0f;

	/** After a respawn, not when joining */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float InvulnerableTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 SlimeCount = 4;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlimeSpawnInterval = 1.5f;

private:

	void Respawn(TWeakObjectPtr<AController> Player);
	void SpawnMissingSlime();
};
