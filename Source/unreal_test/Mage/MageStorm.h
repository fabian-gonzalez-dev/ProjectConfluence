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

	/** Server only, once per enemy and pulse */
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy, float PulseDamage);

	/** Moves the pieces. Time is in pulses, so that something can land exactly on each one */
	virtual void UpdatePieces(float Time) {}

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

/** Water: rain that also slows */
UCLASS()
class AMageDeluge : public AMageStorm
{
	GENERATED_BODY()
public:
	AMageDeluge();
protected:
	virtual void HitEnemy(AMageCharacterBase* Caster, AMageCharacterBase* Enemy, float PulseDamage) override;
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
