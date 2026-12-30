#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MageClasses.h"
#include "MagePlayerState.generated.h"

/** Level and experience. Kept here because it survives a respawn and every player can see it */
UCLASS()
class AMagePlayerState : public APlayerState
{
	GENERATED_BODY()

public:

	int32 GetMageLevel() const { return MageLevel; }

	/** Within the current level: goes back to zero when leveling up */
	int32 GetExperience() const { return Experience; }

	static int32 GetExperienceToNextLevel(int32 Level) { return 50 * Level; }

	/** Server only. Can go up several levels at once, but never above the maximum */
	void AddExperience(int32 Amount, int32 MaxLevel);

	/** Server only. Puts back what the player had saved on their computer */
	void Restore(int32 SavedLevel, int32 SavedExperience, EMageClass SavedClass);

	/** Until then there is nothing worth saving, and doing it would erase the progress */
	bool IsRestored() const { return bRestored; }

	/** Copy of the class of the body, so that its owner can save it */
	EMageClass GetMageClass() const { return MageClass; }
	void SetMageClass(EMageClass NewClass) { MageClass = NewClass; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:

	UPROPERTY(Replicated, VisibleAnywhere, Category="Mage")
	int32 MageLevel = 1;

	UPROPERTY(Replicated, VisibleAnywhere, Category="Mage")
	int32 Experience = 0;

	UPROPERTY(Replicated)
	EMageClass MageClass = EMageClass::Fire;

	UPROPERTY(Replicated)
	bool bRestored = false;
};
