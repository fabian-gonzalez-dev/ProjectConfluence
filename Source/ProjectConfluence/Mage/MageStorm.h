#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageStorm.generated.h"

class AMageCharacterBase;
class UStaticMeshComponent;

/** Base for the ultimates: covers a large area and hits every enemy inside several times */
UCLASS(Abstract)
class AMageStorm : public AActor
{
	GENERATED_BODY()

public:

	AMageStorm();

	/** Taken by an enemy that stays inside from beginning to end */
	float Damage = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Moves the pieces. Time is in pulses, so that something can land exactly on each one */
	virtual void UpdatePieces(float Time) {}

	/** Part of the damage that each pulse deals. The first one is 1. All together must add up to 1 */
	virtual float GetPulseShare(int32 Pulse) const { return 1.0f / PulseCount; }

	// Constructor only
	void SetPulses(int32 Count, float Interval);
	void AddPieces(int32 Count, const TCHAR* ShapePath, const FVector& Scale);

	/** Same random point of the area on every machine for each index and cycle */
	FVector GetRandomSpot(int32 Index, int32 Cycle) const;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 800.0f;

	/** Moves with the caster, and ends if they die */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	bool bFollowCaster = false;

	/** Advances by itself in the direction it was cast, in units per second */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float DriftSpeed = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;

	/** Mark the reach without covering the ground */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Edge;

private:

	void Pulse();

	int32 PulseCount = 5;
	float PulseInterval = 1.0f;
	int32 PulsesDone = 0;
	FTimerHandle PulseTimer;
};

/** Fire: meteors fall on the area */
UCLASS()
class AMageMeteorShower : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageMeteorShower();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Water: rain */
UCLASS()
class AMageDeluge : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageDeluge();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Earth: the ground shakes around where the caster was */
UCLASS()
class AMageEarthquake : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageEarthquake();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Wind: spins around the caster and moves with them */
UCLASS()
class AMageHurricane : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageHurricane();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Ice: snow blown by the wind */
UCLASS()
class AMageBlizzard : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageBlizzard();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Sand: a cloud of dust that advances */
UCLASS()
class AMageSandstorm : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageSandstorm();
protected:
	virtual void UpdatePieces(float Time) override;
};

/** Crystal: crystals fall and stay stuck in the ground, until all of them burst at once */
UCLASS()
class AMageCrystalStorm : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageCrystalStorm();
protected:
	virtual void BeginPlay() override;
	virtual void UpdatePieces(float Time) override;
	virtual float GetPulseShare(int32 Pulse) const override;
};
