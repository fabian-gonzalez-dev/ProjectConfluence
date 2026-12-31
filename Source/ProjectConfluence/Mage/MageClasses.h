#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "Templates/SubclassOf.h"
#include "MageClasses.generated.h"

/** Where abilities come from: a basic element, or a combination of them. Only those that already have abilities */
UENUM()
enum class EMageClass : uint8
{
	Fire,
	Water,
	Earth,
	Wind,
	/** Water and wind */
	Ice,
	/** Earth and wind */
	Sand,
	/** Ice and sand */
	Crystal,

	Count UMETA(Hidden)
};

struct FMageSlotInfo
{
	FString Name;
	TSubclassOf<UMageAbility> Ability;
	/** What it does, in one line */
	FString Description;
};

struct FMageClassInfo
{
	FString Name;
	FLinearColor Color;
	/** Indexed by EMageAbilitySlot */
	FMageSlotInfo Slots[static_cast<int32>(EMageAbilitySlot::Count)];
};

/** What two basic elements become */
struct FMagePair
{
	EMageClass First;
	EMageClass Second;
	FString Name;
	/** Count while it has no abilities yet */
	EMageClass Result = EMageClass::Count;
};

/** What two pairs that share an element become */
struct FMageTriple
{
	/** The shared one */
	EMageClass Core;
	EMageClass First;
	EMageClass Second;
	FString Name;
	/** Count while it has no abilities yet */
	EMageClass Result = EMageClass::Count;
};

/** The elements of a mage and the ability that each button casts. A mage starts with one basic element and adds up to two more. The first
 *  two form a pair, and the third one forms another pair with one of them. Both pairs together are the triple */
USTRUCT()
struct FMageBuild
{
	GENERATED_BODY()

	static constexpr int32 MaxElements = 3;

	FMageBuild() : FMageBuild(EMageClass::Fire) {}

	/** Only with what that class needs, and all its abilities */
	FMageBuild(EMageClass Class);

	/** Basic ones, in the order they were chosen */
	UPROPERTY()
	TArray<EMageClass> Elements;

	/** The one of the first two that forms a pair with the third one. Count if there is no third one, or it was not decided yet */
	UPROPERTY()
	EMageClass Joined = EMageClass::Count;

	/** Where the ability of each button comes from. Indexed by EMageAbilitySlot */
	UPROPERTY()
	TArray<EMageClass> Sources;

	bool operator==(const FMageBuild& Other) const { return Elements == Other.Elements && Joined == Other.Joined && Sources == Other.Sources; }

	EMageClass GetSource(EMageAbilitySlot Slot) const { return Sources[static_cast<int32>(Slot)]; }

	/** The third one also needs to know which of the first two it joins */
	bool CanAdd(EMageClass Element, EMageClass JoinedTo) const;
	void Add(EMageClass Element, EMageClass JoinedTo);

	/** Another element takes the place of one of them, with the same pairs. The buttons that used what is lost change to what takes its place */
	bool CanChange(EMageClass Old, EMageClass New) const;
	void Change(EMageClass Old, EMageClass New);

	/** Null if it does not have it */
	const FMagePair* GetFirstPair() const;
	const FMagePair* GetSecondPair() const;
	const FMageTriple* GetTriple() const;

	/** Whether its abilities can be chosen */
	bool HasSource(EMageClass Class) const;

	/** E.g. Water + Wind */
	FString GetElementNames() const;

	/** Corrects whatever is not possible, since it may come from a file of the player */
	void Validate();
};

namespace MageClasses
{
	inline bool IsBasic(EMageClass Class) { return Class <= EMageClass::Wind; }

	/** In any order. Null unless they are two different basic elements */
	const FMagePair* FindPair(EMageClass First, EMageClass Second);
	/** The first one is the shared element */
	const FMageTriple* FindTriple(EMageClass Core, EMageClass First, EMageClass Second);
	FMageClassInfo GetInfo(EMageClass Class);
	/** The ability that a build casts with a button */
	FMageSlotInfo GetSlot(const FMageBuild& Build, EMageAbilitySlot Slot);
}
