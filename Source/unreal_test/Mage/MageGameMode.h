#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MageGameMode.generated.h"

class AMageEnemy;

/** How many monsters of a kind are kept around the players */
USTRUCT()
struct FMageEnemySpawn
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<AMageEnemy> Enemy;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 MaxAlive = 1;

	/** Appear together, once there is room for all of them */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 GroupSize = 1;
};

/** Prototype rules: respawns dead players and keeps a few monsters around them */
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
	TArray<FMageEnemySpawn> Enemies;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float EnemySpawnInterval = 1.5f;

private:

	void Respawn(TWeakObjectPtr<AController> Player);
	void SpawnMissingEnemies();
	void SpawnGroup(const FMageEnemySpawn& Spawn, const FVector& Center);
};
