#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageHuntingZone.generated.h"

class AMageCharacter;
class AMageEnemy;
class AMagePortal;
class AMageResourceNode;
class UBoxComponent;
class UPostProcessComponent;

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

/** How many places to gather a resource there are in a zone */
USTRUCT()
struct FMageResourceSpawn
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Mage")
	TSubclassOf<AMageResourceNode> Node;

	UPROPERTY(EditAnywhere, Category="Mage")
	int32 Amount = 1;
};

/** Area where monsters appear, near the players that are inside. Place it at floor level. Everywhere else is safe.
 *  This is the first one, and each of the others is a class of its own that changes what lives there and how it looks */
UCLASS()
class AMageHuntingZone : public AActor
{
	GENERATED_BODY()

public:

	AMageHuntingZone();

	virtual void Tick(float DeltaSeconds) override;

	bool Contains(const FVector& Location) const;

	/** Needed to travel to it. It is the highest one of the zone before */
	int32 GetRequiredLevel() const { return FMath::Max(MaxLevel - LevelsPerZone, 1); }

	/** E.g. "Lv. 11-20" */
	FString GetLevels() const { return FString::Printf(TEXT("Lv. %d-%d"), MaxLevel - LevelsPerZone + 1, MaxLevel); }

	const FString& GetZoneName() const { return ZoneName; }
	const FString& GetInhabitants() const { return Inhabitants; }

	/** The zone of a tier, or null */
	static AMageHuntingZone* Find(const UWorld* World, int32 Tier);

	/** Where players arrive */
	UPROPERTY(EditInstanceOnly, Category="Mage")
	TObjectPtr<AMagePortal> Entrance;

	/** Half size */
	UPROPERTY(EditAnywhere, Category="Mage")
	FVector Extent = FVector(3000.0f, 3000.0f, 500.0f);

	UPROPERTY(EditAnywhere, Category="Mage")
	TArray<FMageEnemySpawn> Enemies;

	/** They have their own room, so they never keep monsters from appearing */
	UPROPERTY(EditAnywhere, Category="Mage")
	TArray<FMageEnemySpawn> Animals;

	/** Placed at random when the game starts. Always there, also with nobody inside */
	UPROPERTY(EditAnywhere, Category="Mage")
	TArray<FMageResourceSpawn> Resources;

	/** Of the pieces and resources found here: 1 for the first zone, 2 for the next one and so on */
	UPROPERTY(EditAnywhere, Category="Mage", meta=(ClampMin=1, ClampMax=10))
	int32 Tier = 1;

	/** Its monsters stop giving experience at this level, so that players move on to the next zone */
	UPROPERTY(EditAnywhere, Category="Mage")
	int32 MaxLevel = 10;

	UPROPERTY(EditAnywhere, Category="Mage")
	float SpawnInterval = 1.5f;

	/** Strong monster with a place of its own, or none */
	UPROPERTY(EditAnywhere, Category="Mage")
	TSubclassOf<AMageEnemy> Boss;

	/** From the center of the zone */
	UPROPERTY(EditAnywhere, Category="Mage")
	FVector BossOffset = FVector(2000.0f, 0.0f, 0.0f);

	/** Seconds from its death until it comes back */
	UPROPERTY(EditAnywhere, Category="Mage")
	float BossRespawnTime = 300.0f;

protected:

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Only to see the zone in the editor */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UBoxComponent> Box;

	/** Light and color of everything while the player of this computer is inside */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UPostProcessComponent> Ambience;

	static constexpr int32 LevelsPerZone = 10;

	// Each kind sets these in its constructor
	FString ZoneName = TEXT("Slime Forest");
	FString Inhabitants = TEXT("Slimes, goblins and mushroom brutes");
	/** In stops: negative is darker */
	float Exposure = 0.0f;
	FLinearColor Tint = FLinearColor::White;

private:

	void SpawnMissingEnemies();
	void SpawnBoss();
	void SpawnResources();
	AMageEnemy* SpawnEnemy(TSubclassOf<AMageEnemy> Enemy, const FVector& Floor) const;
	/** At most one group */
	void SpawnMissing(const TArray<FMageEnemySpawn>& Kinds, const TArray<const AMageCharacter*>& Players);
	void SpawnGroup(const FMageEnemySpawn& Spawn, const FVector& Center);
	bool FindSpawnPoint(const FVector& Point, FVector& OutFloor) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMageEnemy>> Spawned;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMageResourceNode>> Nodes;

	UPROPERTY(Transient)
	TObjectPtr<AMageEnemy> LivingBoss;

	double NextBossTime = 0.0;
};
