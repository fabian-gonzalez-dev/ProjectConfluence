#include "MageClasses.h"
#include "MageCrystalAbilities.h"
#include "MageEarthAbilities.h"
#include "MageFireAbilities.h"
#include "MageIceAbilities.h"
#include "MageSandAbilities.h"
#include "MageWaterAbilities.h"
#include "MageWindAbilities.h"

namespace
{
	const TArray<FMagePair>& GetPairs()
	{
		static const TArray<FMagePair> Pairs = {
			{ EMageClass::Water, EMageClass::Wind, TEXT("Ice"), EMageClass::Ice },
			{ EMageClass::Fire, EMageClass::Earth, TEXT("Lava") },
			{ EMageClass::Fire, EMageClass::Water, TEXT("Steam") },
			{ EMageClass::Fire, EMageClass::Wind, TEXT("Lightning") },
			{ EMageClass::Earth, EMageClass::Water, TEXT("Wood") },
			{ EMageClass::Earth, EMageClass::Wind, TEXT("Sand"), EMageClass::Sand },
		};
		return Pairs;
	}

	const TArray<FMageTriple>& GetTriples()
	{
		static const TArray<FMageTriple> Triples = {
			{ EMageClass::Wind, EMageClass::Water, EMageClass::Earth, TEXT("Crystal"), EMageClass::Crystal },
			{ EMageClass::Water, EMageClass::Wind, EMageClass::Earth, TEXT("Frostbloom") },
			{ EMageClass::Earth, EMageClass::Water, EMageClass::Wind, TEXT("Fossil") },
			{ EMageClass::Fire, EMageClass::Water, EMageClass::Wind, TEXT("Storm") },
			{ EMageClass::Water, EMageClass::Fire, EMageClass::Wind, TEXT("Mist") },
			{ EMageClass::Wind, EMageClass::Fire, EMageClass::Water, TEXT("Aurora") },
			{ EMageClass::Fire, EMageClass::Earth, EMageClass::Water, TEXT("Obsidian") },
			{ EMageClass::Earth, EMageClass::Fire, EMageClass::Water, TEXT("Ember") },
			{ EMageClass::Water, EMageClass::Fire, EMageClass::Earth, TEXT("Swamp") },
			{ EMageClass::Fire, EMageClass::Earth, EMageClass::Wind, TEXT("Plasma") },
			{ EMageClass::Earth, EMageClass::Fire, EMageClass::Wind, TEXT("Glass") },
			{ EMageClass::Wind, EMageClass::Fire, EMageClass::Earth, TEXT("Magnetism") },
		};
		return Triples;
	}
}

FMageBuild::FMageBuild(EMageClass Class)
{
	const auto Forms = [Class](const auto& Combination) { return Class < EMageClass::Count && Combination.Result == Class; };
	if (const FMagePair* Pair = GetPairs().FindByPredicate(Forms))
	{
		Elements = { Pair->First, Pair->Second };
	}
	else if (const FMageTriple* Triple = GetTriples().FindByPredicate(Forms))
	{
		Elements = { Triple->First, Triple->Core, Triple->Second };
		Joined = Triple->Core;
	}
	else
	{
		Class = MageClasses::IsBasic(Class) ? Class : EMageClass::Fire;
		Elements = { Class };
	}
	Sources.Init(Class, static_cast<int32>(EMageAbilitySlot::Count));
}

bool FMageBuild::CanAdd(EMageClass Element, EMageClass JoinedTo) const
{
	return Elements.Num() < MaxElements && MageClasses::IsBasic(Element) && !Elements.Contains(Element)
		&& (Elements.Num() < 2 || Elements.Contains(JoinedTo));
}

void FMageBuild::Add(EMageClass Element, EMageClass JoinedTo)
{
	if (CanAdd(Element, JoinedTo))
	{
		Joined = Elements.Num() == 2 ? JoinedTo : EMageClass::Count;
		Elements.Add(Element);
	}
}

bool FMageBuild::CanChange(EMageClass Old, EMageClass New) const
{
	return Elements.Contains(Old) && MageClasses::IsBasic(New) && !Elements.Contains(New);
}

void FMageBuild::Change(EMageClass Old, EMageClass New)
{
	if (!CanChange(Old, New))
	{
		return;
	}

	const FMageBuild Before = *this;
	Elements[Elements.Find(Old)] = New;
	Joined = Joined == Old ? New : Joined;

	const auto GetResult = [](const auto* Combination) { return Combination ? Combination->Result : EMageClass::Count; };
	for (EMageClass& Source : Sources)
	{
		if (HasSource(Source))
		{
			continue;
		}
		const EMageClass Instead = Source == Old ? New
			: Source == GetResult(Before.GetFirstPair()) ? GetResult(GetFirstPair())
			: Source == GetResult(Before.GetSecondPair()) ? GetResult(GetSecondPair()) : GetResult(GetTriple());
		// The combination may not have abilities yet
		Source = Instead == EMageClass::Count ? New : Instead;
	}
}

const FMagePair* FMageBuild::GetFirstPair() const
{
	return Elements.Num() > 1 ? MageClasses::FindPair(Elements[0], Elements[1]) : nullptr;
}

const FMagePair* FMageBuild::GetSecondPair() const
{
	return Elements.Num() > 2 ? MageClasses::FindPair(Joined, Elements[2]) : nullptr;
}

const FMageTriple* FMageBuild::GetTriple() const
{
	return Elements.Num() > 2 ? MageClasses::FindTriple(Joined, Joined == Elements[0] ? Elements[1] : Elements[0], Elements[2]) : nullptr;
}

bool FMageBuild::HasSource(EMageClass Class) const
{
	const FMagePair* First = GetFirstPair();
	const FMagePair* Second = GetSecondPair();
	const FMageTriple* Triple = GetTriple();
	return Class < EMageClass::Count && (Elements.Contains(Class) || (First && First->Result == Class) || (Second && Second->Result == Class)
		|| (Triple && Triple->Result == Class));
}

FString FMageBuild::GetElementNames() const
{
	return FString::JoinBy(Elements, TEXT(" + "), [](EMageClass Element) { return MageClasses::GetInfo(Element).Name; });
}

void FMageBuild::Validate()
{
	const FMageBuild Saved = *this;
	*this = FMageBuild(Saved.Elements.Num() > 0 ? Saved.Elements[0] : EMageClass::Fire);
	for (int32 Index = 1; Index < Saved.Elements.Num(); ++Index)
	{
		Add(Saved.Elements[Index], Saved.Joined);
	}
	for (int32 Slot = 0; Slot < Sources.Num() && Slot < Saved.Sources.Num(); ++Slot)
	{
		if (HasSource(Saved.Sources[Slot]))
		{
			Sources[Slot] = Saved.Sources[Slot];
		}
	}
}

const FMagePair* MageClasses::FindPair(EMageClass First, EMageClass Second)
{
	return GetPairs().FindByPredicate([=](const FMagePair& Pair)
	{
		return (Pair.First == First && Pair.Second == Second) || (Pair.First == Second && Pair.Second == First);
	});
}

const FMageTriple* MageClasses::FindTriple(EMageClass Core, EMageClass First, EMageClass Second)
{
	return GetTriples().FindByPredicate([=](const FMageTriple& Triple)
	{
		return Triple.Core == Core && ((Triple.First == First && Triple.Second == Second) || (Triple.First == Second && Triple.Second == First));
	});
}

FMageSlotInfo MageClasses::GetSlot(const FMageBuild& Build, EMageAbilitySlot Slot)
{
	return GetInfo(Build.GetSource(Slot)).Slots[static_cast<int32>(Slot)];
}

FMageClassInfo MageClasses::GetInfo(EMageClass Class)
{
	switch (Class)
	{
	case EMageClass::Water:
		return { TEXT("Water"), FLinearColor(0.05f, 0.35f, 1.0f),
		{
			{ TEXT("Water Ball"), UMageWaterBallAbility::StaticClass(), TEXT("A ball of water that hits the first enemy") },
			{ TEXT("Wave"), UMageWaveAbility::StaticClass(), TEXT("A wall of water that pushes enemies away") },
			{ TEXT("Geyser"), UMageGeyserAbility::StaticClass(), TEXT("Erupts where you aim, half a second after casting") },
			{ TEXT("Deluge"), UMageDelugeAbility::StaticClass(), TEXT("Rain where you aim: 5 hits in 5 seconds") }
		} };
	case EMageClass::Earth:
		return { TEXT("Earth"), FLinearColor(0.45f, 0.22f, 0.07f),
		{
			{ TEXT("Rock"), UMageRockAbility::StaticClass(), TEXT("A rock that hits the first enemy") },
			{ TEXT("Boulders"), UMageBoulderAbility::StaticClass(), TEXT("A row of five rolling boulders that push enemies away") },
			{ TEXT("Spikes"), UMageSpikesAbility::StaticClass(), TEXT("Spikes come out of the ground around you") },
			{ TEXT("Earthquake"), UMageEarthquakeAbility::StaticClass(), TEXT("The ground shakes around you: 4 hits in 2.4 seconds") }
		} };
	case EMageClass::Wind:
		return { TEXT("Wind"), FLinearColor(0.2f, 0.65f, 0.45f),
		{
			{ TEXT("Wind Blade"), UMageWindBladeAbility::StaticClass(), TEXT("Flies faster than the others and hits the first enemy") },
			{ TEXT("Gust"), UMageGustAbility::StaticClass(), TEXT("A front of air that pushes enemies away") },
			{ TEXT("Tornado"), UMageTornadoAbility::StaticClass(), TEXT("Spins where you aim: 6 hits in 3 seconds") },
			{ TEXT("Hurricane"), UMageHurricaneAbility::StaticClass(), TEXT("Surrounds you and moves with you: 5 hits in 5 seconds") }
		} };
	case EMageClass::Ice:
		return { TEXT("Ice"), FLinearColor(0.35f, 0.75f, 0.95f),
		{
			{ TEXT("Ice Lance"), UMageIceLanceAbility::StaticClass(), TEXT("Flies as fast as the Wind Blade and hits the first enemy") },
			{ TEXT("Frost Wave"), UMageFrostWaveAbility::StaticClass(), TEXT("A front of ice crystals that pushes enemies away") },
			{ TEXT("Ice Burst"), UMageIceBurstAbility::StaticClass(), TEXT("Bursts where you aim, in a single hit") },
			{ TEXT("Blizzard"), UMageBlizzardAbility::StaticClass(), TEXT("Covers where you aim: 5 hits in 5 seconds") }
		} };
	case EMageClass::Sand:
		return { TEXT("Sand"), FLinearColor(0.65f, 0.36f, 0.08f),
		{
			{ TEXT("Sand Shot"), UMageSandShotAbility::StaticClass(), TEXT("Flies as fast as the Wind Blade and hits the first enemy") },
			{ TEXT("Dune"), UMageDuneAbility::StaticClass(), TEXT("A dune that grows on its way and pushes enemies away") },
			{ TEXT("Sinkhole"), UMageSinkholeAbility::StaticClass(), TEXT("The ground sinks where you aim: 4 hits in 2 seconds") },
			{ TEXT("Sandstorm"), UMageSandstormAbility::StaticClass(), TEXT("Starts where you aim and slowly moves on: 5 hits in 5 seconds") }
		} };
	case EMageClass::Crystal:
		return { TEXT("Crystal"), FLinearColor(0.42f, 0.12f, 0.75f),
		{
			{ TEXT("Shard"), UMageShardAbility::StaticClass(), TEXT("Flies as fast as the Wind Blade and hits the first enemy") },
			{ TEXT("Prism"), UMagePrismAbility::StaticClass(), TEXT("Rows of crystals come out of the ground and push enemies away") },
			{ TEXT("Shatter"), UMageShatterAbility::StaticClass(), TEXT("A crystal grows where you aim and bursts after 1 second") },
			{ TEXT("Crystal Storm"), UMageCrystalStormAbility::StaticClass(), TEXT("Crystals fall where you aim: 4 small hits, and a big one when they all burst") }
		} };
	case EMageClass::Fire:
	default:
		return { TEXT("Fire"), FLinearColor(1.0f, 0.35f, 0.0f),
		{
			{ TEXT("Fireball"), UMageFireballAbility::StaticClass(), TEXT("A ball of fire that hits the first enemy") },
			{ TEXT("Flame Wave"), UMageFlameWaveAbility::StaticClass(), TEXT("A wall of flames that pushes enemies away") },
			{ TEXT("Explosion"), UMageFireExplosionAbility::StaticClass(), TEXT("Bursts where you aim and leaves the ground burning for 4 seconds") },
			{ TEXT("Meteor Shower"), UMageMeteorShowerAbility::StaticClass(), TEXT("Meteors fall where you aim: 5 hits in 4 seconds") }
		} };
	}
}
