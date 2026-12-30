#pragma once

#include "CoreMinimal.h"
#include "MageCharacterBase.h"
#include "MageEnemy.generated.h"

class AMageCharacter;
class UStaticMeshComponent;
enum class EMagePetKind : uint8;
enum class EMageRarity : uint8;

/** Base for every monster. Each one decides what to do about the nearest player in UpdateBehavior */
UCLASS(Abstract)
class AMageEnemy : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageEnemy();

	/** Players of this level or higher learn nothing from it. Set by the hunting zone */
	int32 MaxPlayerLevel = MAX_int32;

	/** Of what it drops. Set by the hunting zone */
	int32 Tier = 1;

	/** Shown with its life at the top of the screen. Empty for common monsters */
	virtual FString GetBossName() const { return FString(); }

	/** Given to each player that is near when it dies, if they do not have it yet. Count for none */
	virtual EMagePetKind GetPet() const;

	/** Color of a piece of its body. Its miniature is painted the same */
	virtual FLinearColor GetPartColor(const UStaticMeshComponent* Part) const { return Color; }

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnDied() override;

	/** Server only, every frame while alive and with a living player */
	virtual void UpdateBehavior(AMageCharacter* Target) {}

	/** Server only, when there is no longer anyone near */
	virtual void OnTargetLost() {}

	/** Server only, for each player that is near when it dies */
	virtual void DropLoot(const AMageCharacter* Player) const;

	/** Leaves a random piece of that rarity on the ground */
	void DropItem(const AMageCharacter* Player, EMageRarity Rarity, const FVector& Offset = FVector::ZeroVector) const;

	/** On the ground, below it. Also valid once it is dead, when it no longer collides */
	FVector GetFeetLocation() const;

	bool IsTouching(const AMageCharacterBase* Other) const;

	/** Hurts the target if it is touching it, at most once per attack interval */
	void TryContactAttack(AMageCharacter* Target);

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AttackDamage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AttackInterval = 1.0f;

	/** For each player that is near when it dies, in full: it is not divided */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 ExperienceReward = 10;

	/** Multiplies the chance of dropping equipment, which each player rolls separately */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float LootMultiplier = 1.0f;

	/** For the experience and the loot */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ExperienceRange = 3000.0f;

	/** Players farther than this are ignored */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SightRange = 2500.0f;

	double NextAttackTime = 0.0;

private:

	AMageCharacter* FindNearestPlayer() const;

	bool bHasTarget = false;
};
