#include "MagePlayerState.h"
#include "MageCharacter.h"
#include "Net/UnrealNetwork.h"

void AMagePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMagePlayerState, MageLevel);
	DOREPLIFETIME(AMagePlayerState, Experience);
	DOREPLIFETIME(AMagePlayerState, MageClass);
	DOREPLIFETIME(AMagePlayerState, bRestored);
}

void AMagePlayerState::AddExperience(int32 Amount, int32 MaxLevel)
{
	if (!HasAuthority() || Amount <= 0 || MageLevel >= MaxLevel)
	{
		return;
	}

	const int32 OldLevel = MageLevel;
	Experience += Amount;
	while (MageLevel < MaxLevel && Experience >= GetExperienceToNextLevel(MageLevel))
	{
		Experience -= GetExperienceToNextLevel(MageLevel);
		++MageLevel;
	}
	if (MageLevel >= MaxLevel)
	{
		Experience = 0;
	}

	if (AMageCharacter* Body = GetPawn<AMageCharacter>(); Body && MageLevel > OldLevel)
	{
		Body->RefreshStats(false);
	}

	// Player states are otherwise sent only about once per second
	ForceNetUpdate();
}

void AMagePlayerState::Restore(int32 SavedLevel, int32 SavedExperience, EMageClass SavedClass)
{
	if (!HasAuthority() || bRestored)
	{
		return;
	}

	// The file is on the player's computer, so it may contain anything
	bRestored = true;
	MageLevel = FMath::Clamp(SavedLevel, 1, 100);
	Experience = FMath::Clamp(SavedExperience, 0, GetExperienceToNextLevel(MageLevel) - 1);
	MageClass = SavedClass < EMageClass::Count ? SavedClass : EMageClass::Fire;
	ForceNetUpdate();
}
