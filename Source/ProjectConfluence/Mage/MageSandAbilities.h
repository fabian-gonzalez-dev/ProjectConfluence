#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageProjectile.h"
#include "MageTornado.h"
#include "MageSandAbilities.generated.h"

/** Cloud left by a sand shot. Only its looks: each machine creates its own */
UCLASS()
class AMageDust : public AActor
{
	GENERATED_BODY()

public:

	AMageDust();

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
};

/** Sand projectile: as fast as the one of the wind, and falls apart where it hits */
UCLASS()
class AMageSandShot : public AMageProjectile
{
	GENERATED_BODY()
public:
	AMageSandShot();
};

/** The ground turns and sinks. Hits fewer times than a tornado, but in less time */
UCLASS()
class AMageSinkhole : public AMageTornado
{
	GENERATED_BODY()
public:
	AMageSinkhole();
protected:
	virtual void BeginPlay() override;
	virtual void UpdatePieces(float Time) override;

	/** Carried by the sand towards the center */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Clumps;
};

/** Throws a handful of sand */
UCLASS()
class UMageSandShotAbility : public UMageBasicAbility
{
	GENERATED_BODY()
public:
	UMageSandShotAbility();
};

/** A dune that grows while it advances */
UCLASS()
class UMageDuneAbility : public UMageStrongAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A sinkhole at the aimed point */
UCLASS()
class UMageSinkholeAbility : public UMageAreaAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};

/** A storm that starts at the aimed point and goes on in that direction */
UCLASS()
class UMageSandstormAbility : public UMageUltimateAbility
{
	GENERATED_BODY()
protected:
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;
};
