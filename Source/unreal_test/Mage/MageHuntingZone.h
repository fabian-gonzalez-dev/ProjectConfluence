#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageHuntingZone.generated.h"

class AMageEnemy;
class UBoxComponent;

/** How many monsters of a kind are kept in a zone */
USTRUCT()
struct FMageEnemySpawn
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Mage")
	TSubclassOf<AMageEnemy> Enemy;

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 MaxAlive = 1;

	/** Appear together, once there is room for all of them */
	UPROPERTY(EditAnywhere, Category="Mage")
	int32 GroupSize = 1;
};

/** Area where monsters appear, near the players that are inside. Place it at floor level. Everywhere else is safe */
UCLASS()
class AMageHuntingZone : public AActor
{
	GENERATED_BODY()

public:

	AMageHuntingZone();

	bool Contains(const FVector& Location) const;

	/** Half size */
	UPROPERTY(EditAnywhere, Category="Mage")
	FVector Extent = FVector(3000.0f, 3000.0f, 500.0f);

	UPROPERTY(EditAnywhere, Category="Mage")
	TArray<FMageEnemySpawn> Enemies;

	/** Its monsters stop giving experience at this level, so that players move on to the next zone */
	UPROPERTY(EditAnywhere, Category="Mage")
	int32 MaxLevel = 10;

	UPROPERTY(EditAnywhere, Category="Mage")
	float SpawnInterval = 1.5f;

protected:

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Only to see the zone in the editor */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UBoxComponent> Box;

private:

	void SpawnMissingEnemies();
	void SpawnGroup(const FMageEnemySpawn& Spawn, const FVector& Center);
	bool FindSpawnPoint(const FVector& Point, FVector& OutFloor) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMageEnemy>> Spawned;
};
