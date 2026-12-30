#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MagePet.generated.h"

enum class EMagePetKind : uint8;
class AMageLoot;
class AMagePlayerState;
class UStaticMeshComponent;

/**
 *  Miniature of a monster that follows its owner and brings their pieces. It cannot fight or be hurt.
 *  Every machine moves it by itself, following the same rules; only the server picks things up.
 */
UCLASS()
class AMagePet : public AActor
{
	GENERATED_BODY()

public:

	AMagePet();

	/** Server only */
	static AMagePet* Create(AMagePlayerState* Master);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void Tick(float DeltaSeconds) override;

	/** How far from its owner it notices pieces */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PickupRange = 1000.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Speed = 900.0f;

	/** Every pet is this wide, whatever the size of its monster */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float Radius = 22.0f;

	/** What jumps. The pieces hang from it */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USceneComponent> Figure;

private:

	/** Copies the pieces of the monster, at its new size */
	void TakeShape(EMagePetKind Kind);

	/** Closest piece of its owner, or null if there is none or no room for it */
	AMageLoot* FindLoot(const APawn* Leader) const;

	/** It follows the player and not the body, so it outlives their deaths */
	UPROPERTY(Replicated)
	TObjectPtr<AMagePlayerState> Master;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	/** What it looks like now. Count until it takes a shape */
	EMagePetKind Shown;
};
