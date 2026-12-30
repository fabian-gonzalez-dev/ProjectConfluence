#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MagePets.h"
#include "MageBoss.generated.h"

/** Strong monster at the far end of a hunting zone. Walks towards the nearest player, uses its special attack every few seconds, and
 *  calls smaller monsters each time it loses a quarter of its life. Each one decides its special attack and its looks */
UCLASS(Abstract)
class AMageBoss : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageBoss();

	virtual FString GetBossName() const override { return BossName; }
	virtual EMagePetKind GetPet() const override { return Pet; }
	virtual bool CanBePushed() const override { return false; }

protected:

	/** Server only. Returns how long it takes, in seconds: meanwhile it neither walks nor bites */
	virtual float SpecialAttack(const AMageCharacter* Target) { return 0.0f; }

	/** Jumps on it, after marking where it will land. Returns how long it takes */
	float JumpOn(const AMageCharacter* Target);

	/** Marks a point on the floor, which is hit a moment later */
	void MarkSlam(const FVector& Point, float Radius = 350.0f);

	/** Several projectiles that spread out, with the one in the middle straight at the target */
	void ThrowFan(TSubclassOf<AMageProjectile> Kind, const AMageCharacter* Target, int32 Amount, float DegreesBetween, float Damage);

	virtual void UpdateBehavior(AMageCharacter* Target) override;
	virtual void OnTargetLost() override;
	virtual void DropLoot(const AMageCharacter* Player) const override;
	virtual void OnDied() override;

	// Each kind sets these in its constructor
	FString BossName;
	EMagePetKind Pet = EMagePetKind::Count;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SpecialInterval = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SpecialRange = 1200.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float SlamDamage = 35.0f;

	/** What it calls each time it loses a quarter of its life */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<AMageEnemy> Minion;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 MinionsPerCall = 3;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 PiecesPerPlayer = 3;

private:

	void CallMinions();
	void RemoveMinions();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMageEnemy>> Minions;

	/** Zero until it sees someone */
	double NextSpecialTime = 0.0;

	/** Busy with its special attack until then */
	double RestEnd = 0.0;

	int32 Calls = 0;
};
