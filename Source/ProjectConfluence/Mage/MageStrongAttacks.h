#pragma once

#include "CoreMinimal.h"
#include "MageWave.h"
#include "MageStrongAttacks.generated.h"

/** Fire: a wall of flames */
UCLASS()
class AMageFlameWave : public AMageWave
{
	GENERATED_BODY()
public:
	AMageFlameWave();
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Flames;
};

/** Ice: a front of leaning crystals */
UCLASS()
class AMageFrostWave : public AMageWave
{
	GENERATED_BODY()
public:
	AMageFrostWave();
protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Crystals;
};

/** Water: a wall of water */
UCLASS()
class AMageWaterWave : public AMageWave
{
	GENERATED_BODY()
public:
	AMageWaterWave();
protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;
};

/** Earth: a row of rolling boulders */
UCLASS()
class AMageBoulders : public AMageWave
{
	GENERATED_BODY()
public:
	AMageBoulders();
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Boulders;
};

/** Wind: a front of streaks of air */
UCLASS()
class AMageGust : public AMageWave
{
	GENERATED_BODY()
public:
	AMageGust();
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Streaks;
};

/** Sand: a dune that grows on its way */
UCLASS()
class AMageDune : public AMageWave
{
	GENERATED_BODY()
public:
	AMageDune();
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Mounds;
};
