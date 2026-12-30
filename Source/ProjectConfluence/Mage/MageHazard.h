#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageHazard.generated.h"

class AMageCharacterBase;
class UStaticMeshComponent;

/** Ground that hurts the players who step on it for a while, even if the monster that left it is already dead.
 *  Several of them together hurt the same as one */
UCLASS(Abstract)
class AMageHazard : public AActor
{
	GENERATED_BODY()

public:

	AMageHazard();

	/** Server only. Point is on the floor */
	static void Leave(TSubclassOf<AMageHazard> Kind, AMageCharacterBase* From, const FVector& Point, float DamagePerSecond, float Radius);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Constructor only. What comes out of the ground */
	void AddPuffs(int32 Count, const TCHAR* Shape);

	/** Grows meanwhile, without hurting yet */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Delay = 0.3f;

	/** Once it hurts */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Duration = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor GroundColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor PuffColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FVector PuffScale = FVector::OneVector;

	/** How far they go up */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PuffHeight = 0.0f;

	UPROPERTY(Replicated)
	float Radius = 100.0f;

	float DamagePerSecond = 0.0f;

	/** Its exact reach */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Area;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Puffs;

private:

	void HurtPlayers();
};

/** Trail of a salamander */
UCLASS()
class AMageFlames : public AMageHazard
{
	GENERATED_BODY()

public:

	AMageFlames();
};

/** Poisonous cloud of a mushroom. Takes longer to form, so that there is time to leave */
UCLASS()
class AMageSpores : public AMageHazard
{
	GENERATED_BODY()

public:

	AMageSpores();
};
