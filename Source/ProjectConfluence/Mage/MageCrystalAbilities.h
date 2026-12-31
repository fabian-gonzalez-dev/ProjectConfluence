#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageGeyser.h"
#include "MageProjectile.h"
#include "MageWave.h"
#include "MageCrystalAbilities.generated.h"

/** What a shard leaves stuck where it hits. Only its looks: each machine creates its own */
UCLASS()
class AMageStuckShard : public AActor
{
	GENERATED_BODY()

public:

	AMageStuckShard();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Shards;
};

/** Crystal projectile: as fast as the one of the wind */
UCLASS()
class AMageShard : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageShard();
};

/** A row of crystals that comes out of the ground and sinks again. Only its looks: each machine creates its own */
UCLASS()
class AMageCrystalRow : public AActor
{
	GENERATED_BODY()

public:

	AMageCrystalRow();

	float HalfWidth = 0.0f;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Crystals;
};

/** Does not look like a wave: rows of crystals come out of the ground as it passes, and stay behind for a moment */
UCLASS()
class AMagePrism : public AMageWave
{
	GENERATED_BODY()
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
private:
	FVector Start = FVector::ZeroVector;
	int32 RowsDone = 0;
};

/** A crystal grows and bursts. Takes twice as long as a geyser */
UCLASS()
class AMageShatter : public AMageGeyser
{
	GENERATED_BODY()
public:
	AMageShatter();
protected:
	virtual void BeginPlay() override;
	virtual void UpdateVisuals() override;

	/** Fly in every direction at the burst */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Splinters;
};

/** Throws a sharp crystal */
UCLASS()
class UMageShardAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageShardAbility();
};

/** Crystals come out of the ground, one row after another */
UCLASS()
class UMagePrismAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A crystal that bursts at the aimed point */
UCLASS()
class UMageShatterAbility : public UMageAreaAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** Crystals fall at the aimed point, and burst together at the end */
UCLASS()
class UMageCrystalStormAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
