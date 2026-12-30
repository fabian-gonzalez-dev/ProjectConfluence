#pragma once

#include "CoreMinimal.h"
#include "MageSlime.h"
#include "MageKingSlime.generated.h"

/** Weak slime that comes with its king. Gives almost nothing, so that it is not worth farming */
UCLASS()
class AMageSmallSlime : public AMageSlime
{
	GENERATED_BODY()

public:

	AMageSmallSlime();
};

/** Sub-boss of the first zone. Jumps on the players, after marking where, and calls small slimes as it loses life */
UCLASS()
class AMageKingSlime : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageKingSlime();

	virtual FString GetBossName() const override { return TEXT("King Slime"); }
	virtual EMagePetKind GetPet() const override;
	virtual FLinearColor GetPartColor(const UStaticMeshComponent* Part) const override;
	virtual bool CanBePushed() const override { return false; }

protected:

	virtual void BeginPlay() override;
	virtual void UpdateBehavior(AMageCharacter* Target) override;
	virtual void OnTargetLost() override;
	virtual void DropLoot(const AMageCharacter* Player) const override;
	virtual void OnDied() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float JumpInterval = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float JumpRange = 1200.0f;

	/** Each time it loses a quarter of its life */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 SlimesPerCall = 3;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	int32 PiecesPerPlayer = 3;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Crown;

private:

	void Jump(const AMageCharacter* Target);
	void CallSlimes();
	void RemoveSlimes();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMageSmallSlime>> Slimes;

	/** Zero until it sees someone */
	double NextJumpTime = 0.0;

	/** On the air or recovering until then */
	double RestEnd = 0.0;

	int32 Calls = 0;
};
