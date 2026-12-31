#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/WorldSettings.h"
#include "MageAbility.h"
#include "MageAltar.h"
#include "MageAnimals.h"
#include "MageAttributeSet.h"
#include "MageBat.h"
#include "MageBeetle.h"
#include "MageCave.h"
#include "MageCharacter.h"
#include "MageDesert.h"
#include "MageEarthAbilities.h"
#include "MageEffects.h"
#include "MageFireZone.h"
#include "MageGeyser.h"
#include "MageGoblin.h"
#include "MageHUD.h"
#include "MageHuntingZone.h"
#include "MageIceAbilities.h"
#include "MageItems.h"
#include "MageKingSlime.h"
#include "MageHazard.h"
#include "MageLoot.h"
#include "MageMushroom.h"
#include "MageOutfit.h"
#include "MagePet.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "MagePortal.h"
#include "MageProjectile.h"
#include "MageResourceNode.h"
#include "MageSandAbilities.h"
#include "MageCrystalAbilities.h"
#include "MageSlam.h"
#include "MageSpikes.h"
#include "MageStation.h"
#include "MageStorm.h"
#include "MageStrongAttacks.h"
#include "MageSlime.h"
#include "MageTags.h"
#include "MageTornado.h"
#include "MageTundra.h"
#include "MageVolcano.h"
#include "MageWaterAbilities.h"
#include "MageWave.h"
#include "MageWindAbilities.h"

namespace
{
	/** While it exists, loot and fusions work like in the final game */
	struct FNormalLoot
	{
		const bool bBefore = MageItems::IsEasyLoot();
		FNormalLoot() { MageItems::SetEasyLoot(false); }
		~FNormalLoot() { MageItems::SetEasyLoot(bBefore); }
	};

	/** Empty game world that is advanced by hand */
	struct FTestWorld
	{
		FNormalLoot NormalLoot;
		UWorld* World;

		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			// Normally done by the game mode, which this world does not have
			World->GetWorldSettings()->NotifyBeginPlay();
		}

		~FTestWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Advance(float Seconds)
		{
			constexpr float Step = 1.0f / 60.0f;
			for (float Time = 0.0f; Time < Seconds; Time += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}

		template<typename T>
		T* Spawn(const FVector& Location)
		{
			T* Character = World->SpawnActor<T>(Location, FRotator::ZeroRotator);
			// There is no floor to stand on
			Character->GetCharacterMovement()->GravityScale = 0.0f;
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return Character;
		}

		/** Box with its base at the given location */
		void AddBlock(const FVector& Base, const FVector& Size)
		{
			AStaticMeshActor* Block = World->SpawnActor<AStaticMeshActor>(Base + FVector(0.0f, 0.0f, Size.Z * 0.5f), FRotator::ZeroRotator);
			Block->SetMobility(EComponentMobility::Movable);
			Block->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube")));
			Block->SetActorScale3D(Size / 100.0f);
			Block->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		}

		void AddFloor() { AddBlock(FVector(0.0f, 0.0f, -100.0f), FVector(10000.0f, 10000.0f, 100.0f)); }

		/** Needs a floor */
		template<typename T>
		T* SpawnWalking(float X, float Y)
		{
			const float Height = GetDefault<T>()->GetSimpleCollisionHalfHeight() + 3.0f;
			return World->SpawnActor<T>(FVector(X, Y, Height), FRotator::ZeroRotator);
		}

		template<typename T>
		int32 Count() const
		{
			int32 Total = 0;
			for (T* Actor : TActorRange<T>(World))
			{
				++Total;
			}
			return Total;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageEffectsTest, "Mage.Effects", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageEffectsTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector::ZeroVector);
	UAbilitySystemComponent* ASC = Slime->GetAbilitySystemComponent();
	TestEqual(TEXT("Initial health"), Slime->GetAttributes()->GetHealth(), 60.0f);

	MageCombat::ApplyDamage(nullptr, Slime, 15.0f);
	TestEqual(TEXT("Health after damage"), Slime->GetAttributes()->GetHealth(), 45.0f);

	MageCombat::ApplySlow(nullptr, Slime, 0.5f, 1.0f);
	TestEqual(TEXT("Slowed speed"), Slime->GetCharacterMovement()->MaxWalkSpeed, 110.0f);
	TestTrue(TEXT("Slowed tag"), ASC->HasMatchingGameplayTag(MageTags::State_Slowed));
	Test.Advance(1.2f);
	TestEqual(TEXT("Speed restored"), Slime->GetCharacterMovement()->MaxWalkSpeed, 220.0f);

	// Applied twice: it must refresh, not add up. 10 per second during 1 second
	MageCombat::ApplyBurn(nullptr, Slime, 10.0f, 1.05f);
	MageCombat::ApplyBurn(nullptr, Slime, 10.0f, 1.05f);
	TestTrue(TEXT("Burning tag"), ASC->HasMatchingGameplayTag(MageTags::State_Burning));
	Test.Advance(1.5f);
	TestEqual(TEXT("Health after burning"), Slime->GetAttributes()->GetHealth(), 35.0f);
	TestFalse(TEXT("Burn ended"), ASC->HasMatchingGameplayTag(MageTags::State_Burning));

	MageCombat::ApplyDamage(nullptr, Slime, 1000.0f);
	TestFalse(TEXT("Dead"), Slime->IsAlive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageBasicsTest, "Mage.Basics", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageBasicsTest::RunTest(const FString& Parameters)
{
	// Design rule: the abilities of a slot share their values among all classes, without exceptions
	struct FRule { UClass* Base; TArray<FString> Shared; };
	const FRule Rules[] = {
		{ UMageBasicAbility::StaticClass(), { TEXT("Damage"), TEXT("Cooldown"), TEXT("ManaCost") } },
		{ UMageStrongAbility::StaticClass(), { TEXT("Damage"), TEXT("Cooldown"), TEXT("ManaCost") } },
		{ UMageAreaAbility::StaticClass(), { TEXT("Damage"), TEXT("Cooldown"), TEXT("ManaCost") } },
		{ UMageUltimateAbility::StaticClass(), { TEXT("Damage"), TEXT("Cooldown"), TEXT("ManaCost") } },
	};

	for (int32 Class = 0; Class < static_cast<int32>(EMageClass::Count); ++Class)
	{
		const FMageClassInfo Info = MageClasses::GetInfo(static_cast<EMageClass>(Class));
		for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(Rules); ++Slot)
		{
			const TSubclassOf<UMageAbility> Ability = Info.Slots[Slot].Ability;
			if (!TestNotNull(FString::Printf(TEXT("%s, slot %d"), *Info.Name, Slot), Ability.Get()))
			{
				continue;
			}

			TestTrue(FString::Printf(TEXT("%s belongs in its slot"), *Ability->GetName()), Ability->IsChildOf(Rules[Slot].Base));
			for (const FString& Name : Rules[Slot].Shared)
			{
				const FFloatProperty* Property = FindFProperty<FFloatProperty>(UMageAbility::StaticClass(), *Name);
				TestEqual(FString::Printf(TEXT("%s of %s"), *Name, *Ability->GetName()),
					Property->GetPropertyValue_InContainer(Ability->GetDefaultObject()),
					Property->GetPropertyValue_InContainer(Rules[Slot].Base->GetDefaultObject()));
			}
		}
	}

	// The area attacks also cover the same
	for (UClass* Effect : {AMageFireZone::StaticClass(), AMageGeyser::StaticClass(), AMageSpikes::StaticClass(), AMageTornado::StaticClass(), AMageIceBurst::StaticClass(), AMageSinkhole::StaticClass(), AMageShatter::StaticClass()})
	{
		const FFloatProperty* Property = FindFProperty<FFloatProperty>(Effect, TEXT("Radius"));
		if (TestNotNull(Effect->GetName() + TEXT(" has a radius"), Property))
		{
			TestEqual(TEXT("Radius of ") + Effect->GetName(), Property->GetPropertyValue_InContainer(Effect->GetDefaultObject()), 400.0f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageFireTest, "Mage.Fire", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageFireTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(200.0f, 0.0f, 0.0f));
	AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector(600.0f, 0.0f, 0.0f));
	Slime->SetActorTickEnabled(false);

	APlayerController* Player = Test.World->SpawnActor<APlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Possess(Mage);

	TestTrue(TEXT("Fireball cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	TestEqual(TEXT("One projectile"), Test.Count<AMageProjectile>(), 1);
	TestFalse(TEXT("Fireball on cooldown"), Mage->ActivateSlot(EMageAbilitySlot::Basic));

	Test.Advance(0.6f);
	TestEqual(TEXT("Slime hit through the ally"), Slime->GetAttributes()->GetHealth(), 40.0f);
	TestEqual(TEXT("No friendly fire"), Ally->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("Projectile gone"), Test.Count<AMageProjectile>(), 0);

	// 20 from the explosion and 20 from the burning ground
	TestTrue(TEXT("Explosion cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	TestEqual(TEXT("Explosion damage"), Slime->GetAttributes()->GetHealth(), 20.0f);
	Test.Advance(1.3f);
	TestEqual(TEXT("Burning ground"), Slime->GetAttributes()->GetHealth(), 15.0f);
	TestEqual(TEXT("Mage unharmed"), Mage->GetAttributes()->GetHealth(), 100.0f);

	Test.Advance(3.0f);
	TestFalse(TEXT("40 in total"), Slime->IsAlive());
	TestEqual(TEXT("Fire zone gone"), Test.Count<AMageFireZone>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageWaterTest, "Mage.Water", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageWaterTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(200.0f, 0.0f, 0.0f));
	AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector(500.0f, 0.0f, 0.0f));
	AMageSlime* Side = Test.Spawn<AMageSlime>(FVector(500.0f, 220.0f, 0.0f));
	AMageSlime* Outside = Test.Spawn<AMageSlime>(FVector(500.0f, 600.0f, 0.0f));
	AMageSlime* Behind = Test.Spawn<AMageSlime>(FVector(-200.0f, 0.0f, 0.0f));
	for (AMageSlime* Each : {Slime, Side, Outside, Behind})
	{
		Each->SetActorTickEnabled(false);
	}

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Water;
	Player->Possess(Mage);
	TestTrue(TEXT("Class restored on possession"), Mage->GetBuild() == FMageBuild(EMageClass::Water));

	TestTrue(TEXT("Jet cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	Test.Advance(0.6f);
	TestEqual(TEXT("Jet damage"), Slime->GetAttributes()->GetHealth(), 40.0f);
	TestEqual(TEXT("Does not slow"), Slime->GetCharacterMovement()->MaxWalkSpeed, 220.0f);

	TestTrue(TEXT("Wave cast"), Mage->ActivateSlot(EMageAbilitySlot::Strong));
	Test.Advance(1.0f);
	TestFalse(TEXT("Ball and wave kill"), Slime->IsAlive());
	TestEqual(TEXT("Wave is wide and hits once"), Side->GetAttributes()->GetHealth(), 15.0f);
	TestTrue(TEXT("Pushed away"), Side->GetActorLocation().X > 700.0f);
	TestEqual(TEXT("Out of its width"), Outside->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Behind the caster"), Behind->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Ally not pushed"), Ally->GetActorLocation().X, 200.0);
	TestEqual(TEXT("Wave gone"), Test.Count<AMageWave>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageEarthTest, "Mage.Earth", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageEarthTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(0.0f, 200.0f, 0.0f));
	AMageSlime* Front = Test.Spawn<AMageSlime>(FVector(350.0f, 0.0f, 0.0f));
	AMageSlime* Behind = Test.Spawn<AMageSlime>(FVector(-350.0f, 0.0f, 0.0f));
	AMageSlime* Far = Test.Spawn<AMageSlime>(FVector(-600.0f, 0.0f, 0.0f));
	for (AMageSlime* Each : {Front, Behind, Far})
	{
		Each->SetActorTickEnabled(false);
	}

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Earth;
	Player->Possess(Mage);

	TestTrue(TEXT("Rock cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	Test.Advance(0.5f);
	TestEqual(TEXT("Rock damage"), Front->GetAttributes()->GetHealth(), 40.0f);

	TestTrue(TEXT("Spikes cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	Test.Advance(1.0f);
	TestEqual(TEXT("Can walk"), Behind->GetCharacterMovement()->MaxWalkSpeed, 220.0f);
	TestFalse(TEXT("Rock and spikes kill"), Front->IsAlive());
	TestEqual(TEXT("Hits once, also behind"), Behind->GetAttributes()->GetHealth(), 20.0f);
	TestEqual(TEXT("Out of the radius"), Far->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Ally unharmed"), Ally->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("Mage unharmed"), Mage->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("Spikes gone"), Test.Count<AMageSpikes>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageWindTest, "Mage.Wind", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageWindTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(600.0f, -250.0f, 0.0f));
	AMageSlime* Target = Test.Spawn<AMageSlime>(FVector(700.0f, 0.0f, 0.0f));
	AMageSlime* Side = Test.Spawn<AMageSlime>(FVector(600.0f, 350.0f, 0.0f));
	AMageSlime* Far = Test.Spawn<AMageSlime>(FVector(600.0f, 700.0f, 0.0f));
	Side->SetActorTickEnabled(false);
	Target->SetActorTickEnabled(false);
	Far->SetActorTickEnabled(false);

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Wind;
	Player->Possess(Mage);

	// The other projectiles need 0.35 seconds to get there
	TestTrue(TEXT("Blade cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	Test.Advance(0.3f);
	TestEqual(TEXT("Fast blade"), Target->GetAttributes()->GetHealth(), 40.0f);

	// Without a cursor it is cast 600 units ahead
	TestTrue(TEXT("Tornado cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	Test.Advance(3.4f);
	TestEqual(TEXT("Tornado gone"), Test.Count<AMageTornado>(), 0);
	TestEqual(TEXT("Total damage"), FMath::RoundToFloat(Side->GetAttributes()->GetHealth()), 20.0f);
	TestEqual(TEXT("Out of the radius"), Far->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Ally unharmed"), Ally->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("Does not move enemies"), Side->GetActorLocation(), FVector(600.0f, 350.0f, 0.0f));
	TestEqual(TEXT("They can walk"), Side->GetCharacterMovement()->MaxWalkSpeed, 220.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageSandTest, "Mage.Sand", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageSandTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageSlime* Target = Test.Spawn<AMageSlime>(FVector(700.0f, 0.0f, 0.0f));
	AMageSlime* Side = Test.Spawn<AMageSlime>(FVector(600.0f, 350.0f, 0.0f));
	AMageSlime* Far = Test.Spawn<AMageSlime>(FVector(600.0f, 700.0f, 0.0f));
	// Out of the reach of the sandstorm when it starts, 600 ahead, but on its way
	AMageBeetle* Ahead = Test.Spawn<AMageBeetle>(FVector(1700.0f, 0.0f, 0.0f));
	for (AMageEnemy* Each : TArray<AMageEnemy*>{ Target, Side, Far, Ahead })
	{
		Each->SetActorTickEnabled(false);
	}

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Sand;
	Player->Possess(Mage);

	TestTrue(TEXT("Shot cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	Test.Advance(0.3f);
	TestEqual(TEXT("Fast shot"), Target->GetAttributes()->GetHealth(), 40.0f);
	TestEqual(TEXT("Leaves dust where it hits"), Test.Count<AMageDust>(), 1);
	Test.Advance(0.5f);
	TestEqual(TEXT("Which disappears"), Test.Count<AMageDust>(), 0);

	TestTrue(TEXT("Sinkhole cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	Test.Advance(2.2f);
	TestEqual(TEXT("Sinkhole gone"), Test.Count<AMageSinkhole>(), 0);
	TestEqual(TEXT("Total damage"), Side->GetAttributes()->GetHealth(), 20.0f);
	TestEqual(TEXT("Out of the radius"), Far->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Does not move enemies"), Side->GetActorLocation(), FVector(600.0f, 350.0f, 0.0f));

	Target->Destroy();
	TestTrue(TEXT("Sandstorm cast"), Mage->ActivateSlot(EMageAbilitySlot::Ultimate));
	Test.Advance(1.5f);
	TestEqual(TEXT("Does not reach yet"), Ahead->GetAttributes()->GetHealth(), 150.0f);
	Test.Advance(4.1f);
	TestTrue(TEXT("Reaches what is ahead"), Ahead->GetAttributes()->GetHealth() < 150.0f);
	TestEqual(TEXT("Sandstorm gone"), Test.Count<AMageStorm>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageCrystalTest, "Mage.Crystal", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageCrystalTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageSlime* Target = Test.Spawn<AMageSlime>(FVector(700.0f, 0.0f, 0.0f));
	AMageBeetle* Side = Test.Spawn<AMageBeetle>(FVector(600.0f, 350.0f, 0.0f));
	AMageSlime* Far = Test.Spawn<AMageSlime>(FVector(600.0f, 700.0f, 0.0f));
	for (AMageEnemy* Each : TArray<AMageEnemy*>{ Target, Side, Far })
	{
		Each->SetActorTickEnabled(false);
	}

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Crystal;
	Player->Possess(Mage);

	TestTrue(TEXT("Shard cast"), Mage->ActivateSlot(EMageAbilitySlot::Basic));
	Test.Advance(0.3f);
	TestEqual(TEXT("Fast shard"), Target->GetAttributes()->GetHealth(), 40.0f);
	TestEqual(TEXT("Stays stuck where it hits"), Test.Count<AMageStuckShard>(), 1);
	Test.Advance(0.5f);
	TestEqual(TEXT("For a moment"), Test.Count<AMageStuckShard>(), 0);

	TestTrue(TEXT("Shatter cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	Test.Advance(0.9f);
	TestEqual(TEXT("Does not burst yet"), Side->GetAttributes()->GetHealth(), 150.0f);
	Test.Advance(0.2f);
	TestEqual(TEXT("All the damage at once"), Side->GetAttributes()->GetHealth(), 110.0f);
	TestEqual(TEXT("Out of the radius"), Far->GetAttributes()->GetHealth(), 60.0f);
	Test.Advance(0.6f);
	TestEqual(TEXT("Shatter gone"), Test.Count<AMageShatter>(), 0);

	Target->Destroy();
	Far->Destroy();
	TestTrue(TEXT("Storm cast"), Mage->ActivateSlot(EMageAbilitySlot::Ultimate));
	Test.Advance(0.85f);
	TestEqual(TEXT("A small hit"), Side->GetAttributes()->GetHealth(), 100.0f);
	Test.Advance(2.65f);
	TestEqual(TEXT("Four of them"), Side->GetAttributes()->GetHealth(), 70.0f);
	Test.Advance(0.4f);
	TestEqual(TEXT("And a big one"), Side->GetAttributes()->GetHealth(), 10.0f);
	Test.Advance(0.6f);
	TestEqual(TEXT("Storm gone"), Test.Count<AMageStorm>(), 0);

	TestTrue(TEXT("Prism cast"), Mage->ActivateSlot(EMageAbilitySlot::Strong));
	Test.Advance(0.4f);
	TestTrue(TEXT("One row after another"), Test.Count<AMageCrystalRow>() > 2);
	Test.Advance(1.1f);
	TestEqual(TEXT("Rows gone"), Test.Count<AMageCrystalRow>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageStrongTest, "Mage.Strong", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageStrongTest::RunTest(const FString& Parameters)
{
	for (int32 Class = 0; Class < static_cast<int32>(EMageClass::Count); ++Class)
	{
		FTestWorld Test;
		AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
		AMageBeetle* Near = Test.Spawn<AMageBeetle>(FVector(250.0f, 0.0f, 0.0f));
		AMageBeetle* Second = Test.Spawn<AMageBeetle>(FVector(500.0f, 0.0f, 0.0f));
		AMageBeetle* Behind = Test.Spawn<AMageBeetle>(FVector(-250.0f, 0.0f, 0.0f));
		for (AMageBeetle* Each : {Near, Second, Behind})
		{
			Each->SetActorTickEnabled(false);
		}

		AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
		Player->SetAsLocalPlayerController();
		Player->Build = static_cast<EMageClass>(Class);
		Player->Possess(Mage);

		const FString Name = MageClasses::GetInfo(static_cast<EMageClass>(Class)).Name;
		TestTrue(Name + TEXT(": cast"), Mage->ActivateSlot(EMageAbilitySlot::Strong));
		Test.Advance(1.2f);
		TestEqual(Name + TEXT(": damages once"), Near->GetAttributes()->GetHealth(), 105.0f);
		// The one in front is stopped by the second, so the push is measured on the last one hit
		TestTrue(Name + TEXT(": pushes away"), Second->GetActorLocation().X > 800.0);
		TestEqual(Name + TEXT(": second enemy"), Second->GetAttributes()->GetHealth(), 105.0f);
		TestEqual(Name + TEXT(": not behind"), Behind->GetAttributes()->GetHealth(), 150.0f);
	}

	// All cover the same: 5 meters wide and about 9 long
	for (EMageClass Class : {EMageClass::Fire, EMageClass::Water, EMageClass::Earth, EMageClass::Wind, EMageClass::Ice, EMageClass::Sand, EMageClass::Crystal})
	{
		FTestWorld Test;
		AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
		AMageBeetle* Left = Test.Spawn<AMageBeetle>(FVector(200.0f, -250.0f, 0.0f));
		AMageBeetle* Right = Test.Spawn<AMageBeetle>(FVector(200.0f, 250.0f, 0.0f));
		AMageBeetle* End = Test.Spawn<AMageBeetle>(FVector(900.0f, 0.0f, 0.0f));
		AMageBeetle* TooWide = Test.Spawn<AMageBeetle>(FVector(500.0f, 420.0f, 0.0f));
		AMageBeetle* TooFar = Test.Spawn<AMageBeetle>(FVector(1250.0f, 200.0f, 0.0f));

		AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
		Player->SetAsLocalPlayerController();
		Player->Build = Class;
		Player->Possess(Mage);
		for (AMageBeetle* Each : {Left, Right, End, TooWide, TooFar})
		{
			Each->SetActorTickEnabled(false);
		}

		const FString Name = MageClasses::GetInfo(Class).Name;
		Mage->ActivateSlot(EMageAbilitySlot::Strong);
		Test.Advance(1.2f);
		for (const AMageBeetle* Each : {Left, Right, End})
		{
			TestEqual(Name + TEXT(": inside the wave"), Each->GetAttributes()->GetHealth(), 105.0f);
		}
		for (const AMageBeetle* Each : {TooWide, TooFar})
		{
			TestEqual(Name + TEXT(": outside the wave"), Each->GetAttributes()->GetHealth(), 150.0f);
		}
		TestEqual(Name + TEXT(": gone"), Test.Count<AMageWave>(), 0);
	}

	// On a real floor, where friction stops it
	FTestWorld Test;
	Test.AddFloor();
	AMageBeetle* Beetle = Test.SpawnWalking<AMageBeetle>(0.0f, 0.0f);
	Test.Advance(0.2f);
	const double Start = Beetle->GetActorLocation().X;
	MageCombat::Knockback(Beetle, FVector::ForwardVector);
	Test.Advance(2.0f);
	const double Pushed = Beetle->GetActorLocation().X - Start;
	AddInfo(FString::Printf(TEXT("Knockback distance: %.0f"), Pushed));
	TestTrue(FString::Printf(TEXT("About 4 meters (%.0f)"), Pushed), Pushed > 350.0 && Pushed < 500.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageUltimateTest, "Mage.Ultimate", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageUltimateTest::RunTest(const FString& Parameters)
{
	for (int32 Class = 0; Class < static_cast<int32>(EMageClass::Count); ++Class)
	{
		FTestWorld Test;
		AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
		AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(300.0f, -300.0f, 0.0f));
		// Inside both around the caster and around the point aimed at, 600 ahead
		AMageBeetle* Inside = Test.Spawn<AMageBeetle>(FVector(500.0f, 400.0f, 0.0f));
		AMageBeetle* Outside = Test.Spawn<AMageBeetle>(FVector(500.0f, 1100.0f, 0.0f));
		Inside->SetActorTickEnabled(false);
		Outside->SetActorTickEnabled(false);

		AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
		Player->SetAsLocalPlayerController();
		Player->Build = static_cast<EMageClass>(Class);
		Player->Possess(Mage);

		const FString Name = MageClasses::GetInfo(static_cast<EMageClass>(Class)).Name;
		TestTrue(Name + TEXT(": cast"), Mage->ActivateSlot(EMageAbilitySlot::Ultimate));
		Test.Advance(5.6f);
		TestEqual(Name + TEXT(": does not slow"), Inside->GetCharacterMovement()->MaxWalkSpeed, 130.0f);
		TestEqual(Name + TEXT(": total damage"), Inside->GetAttributes()->GetHealth(), 50.0f);
		TestEqual(Name + TEXT(": out of reach"), Outside->GetAttributes()->GetHealth(), 150.0f);
		TestEqual(Name + TEXT(": ally unharmed"), Ally->GetAttributes()->GetHealth(), 100.0f);
		TestEqual(Name + TEXT(": gone"), Test.Count<AMageStorm>(), 0);
		TestFalse(Name + TEXT(": long cooldown"), Mage->ActivateSlot(EMageAbilitySlot::Ultimate));
	}

	{
		FTestWorld Test;
		AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
		AMageBeetle* Beetle = Test.Spawn<AMageBeetle>(FVector(2000.0f, 0.0f, 0.0f));
		Beetle->SetActorTickEnabled(false);
		AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
		Player->SetAsLocalPlayerController();
		Player->Build = EMageClass::Wind;
		Player->Possess(Mage);

		Mage->ActivateSlot(EMageAbilitySlot::Ultimate);
		Test.Advance(1.5f);
		TestEqual(TEXT("Hurricane does not reach yet"), Beetle->GetAttributes()->GetHealth(), 150.0f);
		Mage->SetActorLocation(FVector(1500.0f, 0.0f, 0.0f));
		Test.Advance(1.0f);
		TestEqual(TEXT("Hurricane follows the mage"), Beetle->GetAttributes()->GetHealth(), 130.0f);
		Mage->Die();
		Test.Advance(0.1f);
		TestEqual(TEXT("Hurricane ends with the mage"), Test.Count<AMageStorm>(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageGeyserTest, "Mage.Geyser", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageGeyserTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageCharacter* Ally = Test.Spawn<AMageCharacter>(FVector(600.0f, -200.0f, 0.0f));
	// Cast 600 units ahead, since there is no cursor
	AMageSlime* Inside = Test.Spawn<AMageSlime>(FVector(600.0f, 350.0f, 0.0f));
	AMageSlime* Outside = Test.Spawn<AMageSlime>(FVector(600.0f, 700.0f, 0.0f));
	Inside->SetActorTickEnabled(false);
	Outside->SetActorTickEnabled(false);

	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Build = EMageClass::Water;
	Player->Possess(Mage);

	TestTrue(TEXT("Cast"), Mage->ActivateSlot(EMageAbilitySlot::Area));
	Test.Advance(0.4f);
	TestEqual(TEXT("Warns before bursting"), Inside->GetAttributes()->GetHealth(), 60.0f);
	Test.Advance(1.0f);
	TestEqual(TEXT("Hits once"), Inside->GetAttributes()->GetHealth(), 20.0f);
	TestEqual(TEXT("Does not move enemies"), Inside->GetActorLocation(), FVector(600.0f, 350.0f, 0.0f));
	TestEqual(TEXT("Out of the radius"), Outside->GetAttributes()->GetHealth(), 60.0f);
	TestEqual(TEXT("Ally unharmed"), Ally->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("Gone"), Test.Count<AMageGeyser>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageInvulnerableTest, "Mage.Invulnerable", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageInvulnerableTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);

	MageCombat::ApplyInvulnerability(Mage, 2.0f);
	MageCombat::ApplyDamage(nullptr, Mage, 30.0f);
	MageCombat::ApplySlow(nullptr, Mage, 0.5f, 5.0f);
	TestEqual(TEXT("No damage"), Mage->GetAttributes()->GetHealth(), 100.0f);
	TestEqual(TEXT("No slow"), Mage->GetCharacterMovement()->MaxWalkSpeed, 500.0f);

	Test.Advance(2.2f);
	MageCombat::ApplyDamage(nullptr, Mage, 30.0f);
	TestEqual(TEXT("Damage once it ends"), Mage->GetAttributes()->GetHealth(), 70.0f);
	TestTrue(TEXT("Visible once it ends"), Mage->GetMesh()->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageSlimeTest, "Mage.Slime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageSlimeTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector(110.0f, 0.0f, 0.0f));

	// Contact damage lands once per second: at 0 and at 1
	Test.Advance(1.5f);
	TestEqual(TEXT("Contact damage"), Mage->GetAttributes()->GetHealth(), 80.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageBatTest, "Mage.Bat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageBatTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	AMageBat* Bat = Test.SpawnWalking<AMageBat>(700.0f, 0.0f);

	Test.Advance(1.0f);
	TestEqual(TEXT("Not there yet"), Mage->GetAttributes()->GetHealth(), 100.0f);
	Test.Advance(1.8f);
	TestTrue(TEXT("Reached and bit the mage"), Mage->GetAttributes()->GetHealth() < 100.0f);

	MageCombat::ApplyDamage(Mage, Bat, 20.0f);
	TestFalse(TEXT("Dies from one basic attack"), Bat->IsAlive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageGoblinTest, "Mage.Goblin", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageGoblinTest::RunTest(const FString& Parameters)
{
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageGoblin* Goblin = Test.SpawnWalking<AMageGoblin>(600.0f, 0.0f);
		AMageSlime* Slime = Test.SpawnWalking<AMageSlime>(300.0f, 0.0f);
		Slime->SetActorTickEnabled(false);

		Test.Advance(2.2f);
		TestEqual(TEXT("Stone hits the mage"), Mage->GetAttributes()->GetHealth(), 90.0f);
		TestEqual(TEXT("Stone passes through other monsters"), Slime->GetAttributes()->GetHealth(), 60.0f);
		TestTrue(TEXT("Stays at its distance"), FMath::IsNearlyEqual(Goblin->GetActorLocation().X, 600.0, 5.0));
	}
	{
		FTestWorld Test;
		Test.AddFloor();
		Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageGoblin* Goblin = Test.SpawnWalking<AMageGoblin>(200.0f, 0.0f);
		Test.Advance(2.0f);
		TestTrue(TEXT("Backs off"), Goblin->GetActorLocation().X > 440.0);
	}
	{
		FTestWorld Test;
		Test.AddFloor();
		Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		Test.AddBlock(FVector(300.0f, 0.0f, 0.0f), FVector(50.0f, 1000.0f, 300.0f));
		Test.SpawnWalking<AMageGoblin>(600.0f, 0.0f);
		Test.Advance(1.5f);
		TestEqual(TEXT("Does not throw through walls"), Test.Count<AMageGoblinStone>(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageBeetleTest, "Mage.Beetle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageBeetleTest::RunTest(const FString& Parameters)
{
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageBeetle* Beetle = Test.SpawnWalking<AMageBeetle>(600.0f, 0.0f);
		// Characters without a local controller do not move
		APlayerController* Player = Test.World->SpawnActor<APlayerController>();
		Player->SetAsLocalPlayerController();
		Player->Possess(Mage);

		Test.Advance(0.5f);
		TestTrue(TEXT("Warns first"), Beetle->GetPhase() == EMageBeetlePhase::Aim);
		Test.Advance(1.7f);
		TestEqual(TEXT("Charge hits once"), Mage->GetAttributes()->GetHealth(), 75.0f);
		TestTrue(FString::Printf(TEXT("Knocked back (to %.0f)"), Mage->GetActorLocation().X), Mage->GetActorLocation().X < -150.0);
		TestTrue(TEXT("Rests afterwards"), Beetle->GetPhase() == EMageBeetlePhase::Rest);
	}
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		Test.SpawnWalking<AMageBeetle>(600.0f, 0.0f);
		Test.Advance(0.5f);
		Mage->SetActorLocation(Mage->GetActorLocation() + FVector(0.0f, 250.0f, 0.0f));
		Test.Advance(1.7f);
		TestEqual(TEXT("Dodged by stepping aside"), Mage->GetAttributes()->GetHealth(), 100.0f);
	}
	{
		FTestWorld Test;
		Test.AddFloor();
		Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageBeetle* Beetle = Test.SpawnWalking<AMageBeetle>(600.0f, 0.0f);
		Test.AddBlock(FVector(300.0f, 0.0f, 0.0f), FVector(50.0f, 1000.0f, 300.0f));
		Test.Advance(1.6f);
		TestTrue(TEXT("A wall ends the charge"), Beetle->GetPhase() == EMageBeetlePhase::Rest);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagePortalTest, "Mage.Portal", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMagePortalTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMagePortal* City = Test.World->SpawnActor<AMagePortal>(FVector(300.0f, 0.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f));
	AMagePortal* Hunt = Test.World->SpawnActor<AMagePortal>(FVector(4000.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	City->Destination = Hunt;
	Hunt->Destination = City;
	City->bHealsOnArrival = true;

	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	APlayerController* Player = Test.World->SpawnActor<APlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Possess(Mage);
	MageCombat::ApplyDamage(nullptr, Mage, 40.0f);

	// The slime chases the mage through the portal, but cannot follow
	AMageSlime* Slime = Test.SpawnWalking<AMageSlime>(-250.0f, 0.0f);
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Mage->AddMovementInput(FVector::ForwardVector);
		Test.Advance(0.01f);
		if (Mage->GetActorLocation().X > 2000.0)
		{
			break;
		}
	}
	TestTrue(FString::Printf(TEXT("Arrives in front of the other portal (%.0f)"), Mage->GetActorLocation().X),
		FMath::IsNearlyEqual(Mage->GetActorLocation().X, 4250.0, 30.0));
	const float Health = Mage->GetAttributes()->GetHealth();
	MageCombat::ApplyDamage(nullptr, Mage, 10.0f);
	TestTrue(TEXT("The hunting zone does not heal"), Health <= 60.0f);
	TestEqual(TEXT("Protected on arrival"), Mage->GetAttributes()->GetHealth(), Health);

	Slime->SetActorLocation(FVector(300.0f, 0.0f, 50.0f));
	Test.Advance(1.0f);
	TestTrue(TEXT("Monsters do not travel"), Slime->GetActorLocation().X < 1000.0);
	TestTrue(TEXT("Does not bounce back"), Mage->GetActorLocation().X > 4000.0);

	Mage->SetActorLocation(FVector(4000.0f, 0.0f, 100.0f));
	Test.Advance(0.1f);
	TestTrue(FString::Printf(TEXT("The way back works (%.0f)"), Mage->GetActorLocation().X), FMath::IsNearlyEqual(Mage->GetActorLocation().X, 50.0, 30.0));
	TestEqual(TEXT("The city heals"), Mage->GetAttributes()->GetHealth(), Mage->GetAttributes()->GetMaxHealth());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageZoneTest, "Mage.Zone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageZoneTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageHuntingZone* Zone = Test.World->SpawnActor<AMageHuntingZone>(FVector(3000.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Zone->Extent = FVector(1500.0f, 1500.0f, 500.0f);
	// Covers part of the zone, to check that nothing appears on top
	Test.AddBlock(FVector(3000.0f, 1000.0f, 0.0f), FVector(2000.0f, 600.0f, 200.0f));

	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	Test.Advance(8.0f);
	TestEqual(TEXT("Nothing appears while nobody is inside"), Test.Count<AMageEnemy>(), 0);

	Mage->SetActorLocation(FVector(3000.0f, 0.0f, 100.0f));
	TArray<AMageEnemy*> Seen;
	for (int32 Step = 0; Step < 150; ++Step)
	{
		// Kept alive during the whole test
		MageCombat::ApplyInvulnerability(Mage, 1.0f);
		Test.Advance(0.1f);
		for (AMageEnemy* Enemy : TActorRange<AMageEnemy>(Test.World))
		{
			if (!Seen.Contains(Enemy))
			{
				Seen.Add(Enemy);
				Enemy->SetActorTickEnabled(false);
				TestTrue(TEXT("Appears inside the zone"), Zone->Contains(Enemy->GetActorLocation()));
				TestTrue(TEXT("Appears on the floor"), Enemy->GetActorLocation().Z < 100.0);
			}
		}
	}
	TestEqual(TEXT("All of them and no more: 7 monsters and 5 animals"), Seen.Num(), 12);

	// Killing one kind as soon as it appears does not keep the others away
	FTestWorld Hunt;
	Hunt.AddFloor();
	Hunt.World->SpawnActor<AMageHuntingZone>(FVector::ZeroVector, FRotator::ZeroRotator);
	AMageCharacter* Hunter = Hunt.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	for (int32 Step = 0; Step < 450; ++Step)
	{
		MageCombat::ApplyInvulnerability(Hunter, 1.0f);
		Hunt.Advance(0.1f);
		for (AMageEnemy* Enemy : TActorRange<AMageEnemy>(Hunt.World))
		{
			Enemy->SetActorTickEnabled(false);
			if (Enemy->IsA<AMageSlime>() && Enemy->IsAlive())
			{
				MageCombat::ApplyDamage(nullptr, Enemy, 1000.0f);
			}
		}
	}
	TestEqual(TEXT("No bats, they live in the cave"), Hunt.Count<AMageBat>(), 0);
	TestEqual(TEXT("The goblins appear"), Hunt.Count<AMageGoblin>(), 2);
	TestEqual(TEXT("The mushroom appears"), Hunt.Count<AMageMushroomBrute>(), 1);
	TestEqual(TEXT("No beetles, they live in the desert"), Hunt.Count<AMageBeetle>(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageZonesTest, "Mage.Zones", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageZonesTest::RunTest(const FString& Parameters)
{
	// What lives in each one. Everything appears, dies, and gives the miniature of its boss
	const TSubclassOf<AMageHuntingZone> Zones[] = { AMageHuntingZone::StaticClass(), AMageCaveZone::StaticClass(), AMageDesertZone::StaticClass(),
		AMageTundraZone::StaticClass(), AMageVolcanoZone::StaticClass() };
	TArray<EMagePetKind> Pets;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Zones); ++Index)
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageHuntingZone* Zone = Test.World->SpawnActor<AMageHuntingZone>(Zones[Index], FVector::ZeroVector, FRotator::ZeroRotator);
		const FString Name = Zone->GetZoneName() + TEXT(": ");
		TestTrue(Name + TEXT("one tier and ten levels more than the one before"), Zone->Tier == Index + 1 && Zone->MaxLevel == (Index + 1) * 10);
		TestTrue(Name + TEXT("is found by its tier"), AMageHuntingZone::Find(Test.World, Index + 1) == Zone);

		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(-1000.0f, 0.0f);
		int32 Expected = 1;
		for (const FMageEnemySpawn& Spawn : Zone->Enemies) { Expected += Spawn.MaxAlive; }
		for (const FMageEnemySpawn& Spawn : Zone->Animals) { Expected += Spawn.MaxAlive; }
		for (int32 Step = 0; Step < 60 && Test.Count<AMageEnemy>() < Expected; ++Step)
		{
			MageCombat::ApplyInvulnerability(Mage, 2.0f);
			Test.Advance(0.5f);
			for (AMageEnemy* Enemy : TActorRange<AMageEnemy>(Test.World)) { Enemy->SetActorTickEnabled(false); }
		}
		TestEqual(Name + TEXT("everything appears"), Test.Count<AMageEnemy>(), Expected);
		for (const AMageEnemy* Enemy : TActorRange<AMageEnemy>(Test.World))
		{
			const float Common = Enemy->GetClass()->GetDefaultObject<AMageEnemy>()->GetInitialHealth();
			TestEqual(Name + Enemy->GetClass()->GetName() + TEXT(" has the life of its tier"), Enemy->GetAttributes()->GetMaxHealth(), Common * (1.0f + 0.5f * Index));
			TestTrue(Name + TEXT("of its tier"), Enemy->Tier == Index + 1 && Enemy->MaxPlayerLevel == Zone->MaxLevel);
		}
		const AMageEnemy* Boss = Zone->Boss.GetDefaultObject();
		TestFalse(Name + TEXT("the boss has a name"), Boss->GetBossName().IsEmpty());
		TestTrue(Name + TEXT("its pet is itself"), MagePets::GetMonster(Boss->GetPet()) == Zone->Boss);
		TestFalse(Name + TEXT("and is not that of another"), Pets.Contains(Boss->GetPet()));
		Pets.Add(Boss->GetPet());
	}
	TestEqual(TEXT("There is one for each skin, besides the first"), Pets.Num(), MagePets::KindCount - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageMonstersTest, "Mage.Monsters", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageMonstersTest::RunTest(const FString& Parameters)
{
	// Every one of them manages to hurt a player that stays still
	const TSubclassOf<AMageEnemy> Kinds[] = { AMageMushroomBrute::StaticClass(), AMageRat::StaticClass(), AMageSpider::StaticClass(), AMageScorpion::StaticClass(), AMageMummy::StaticClass(), AMageWolf::StaticClass(),
		AMageFrostShaman::StaticClass(), AMageIceGolem::StaticClass(), AMageSalamander::StaticClass(), AMageImp::StaticClass(), AMageMagmaGolem::StaticClass(),
		AMageSpiderQueen::StaticClass(), AMageEmperorScorpion::StaticClass(), AMageFrostGiant::StaticClass(), AMageMagmaLord::StaticClass() };
	for (const TSubclassOf<AMageEnemy>& Kind : Kinds)
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageEnemy* Enemy = Test.World->SpawnActor<AMageEnemy>(Kind, FVector(600.0f, 0.0f, Kind.GetDefaultObject()->GetSimpleCollisionHalfHeight() + 3.0f), FRotator::ZeroRotator);
		if (!TestNotNull(Kind->GetName() + TEXT(" appears"), Enemy))
		{
			continue;
		}
		bool bHurt = false;
		for (int32 Step = 0; Step < 80 && !bHurt; ++Step)
		{
			Test.Advance(0.1f);
			bHurt = Mage->GetAttributes()->GetHealth() < 100.0f;
		}
		TestTrue(Kind->GetName() + TEXT(" hurts"), bHurt);
	}

	// Frost slows and venom goes on
	FTestWorld Test;
	Test.AddFloor();
	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	Test.SpawnWalking<AMageScorpion>(120.0f, 0.0f);
	Test.Advance(0.5f);
	TestTrue(TEXT("The sting goes on hurting"), Mage->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Burning));

	FTestWorld Snow;
	Snow.AddFloor();
	Mage = Snow.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	Snow.SpawnWalking<AMageFrostShaman>(600.0f, 0.0f);
	bool bSlowed = false;
	for (int32 Step = 0; Step < 40 && !bSlowed; ++Step)
	{
		Snow.Advance(0.1f);
		bSlowed = Mage->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Slowed);
	}
	TestTrue(TEXT("Frost slows"), bSlowed);

	// A higher tier hits harder and teaches more
	FTestWorld Strong;
	Mage = Strong.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMageSlime* Slime = Strong.Spawn<AMageSlime>(FVector(110.0f, 0.0f, 0.0f));
	Slime->JoinZone(3, 30);
	Strong.Advance(0.5f);
	TestEqual(TEXT("80 % more damage in the third tier"), Mage->GetAttributes()->GetHealth(), 82.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageHazardsTest, "Mage.Hazards", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageHazardsTest::RunTest(const FString& Parameters)
{
	const auto Life = [](const AMageCharacterBase* Who) { return Who->GetAttributes()->GetHealth(); };

	// Rats bite more often together
	float Bitten[2];
	for (int32 Case = 0; Case < 2; ++Case)
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageRat* Rat = Test.SpawnWalking<AMageRat>(150.0f, 0.0f);
		for (int32 Index = 0; Case == 1 && Index < 3; ++Index)
		{
			// Only there to be counted
			Test.SpawnWalking<AMageRat>(-150.0f, (Index - 1) * 80.0f)->SetActorTickEnabled(false);
		}
		Test.Advance(8.0f);
		Bitten[Case] = 100.0f - Life(Mage);
		TestTrue(TEXT("The rat stays close"), FVector::Dist2D(Rat->GetActorLocation(), Mage->GetActorLocation()) < 400.0);
	}
	TestTrue(FString::Printf(TEXT("A pack bites more often: %.0f alone, %.0f together"), Bitten[0], Bitten[1]), Bitten[0] >= 16.0f && Bitten[1] >= Bitten[0] * 1.3f);

	// The mushroom warns, poisons whoever stays, and once more when it dies
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageMushroomBrute* Brute = Test.SpawnWalking<AMageMushroomBrute>(190.0f, 0.0f);
		Test.Advance(0.6f);
		TestTrue(TEXT("Releases the spores, which do not hurt yet"), Test.Count<AMageSpores>() == 1 && Life(Mage) == 100.0f);
		Test.Advance(0.9f);
		TestTrue(TEXT("Then they poison"), Life(Mage) < 100.0f);

		MageCombat::ApplyDamage(nullptr, Brute, 1000.0f);
		TestEqual(TEXT("More when it dies"), Test.Count<AMageSpores>(), 2);
		Test.Advance(3.0f);
		const float Before = Life(Mage);
		Test.Advance(1.0f);
		TestTrue(TEXT("They go on without it"), Life(Mage) < Before);
		Test.Advance(2.5f);
		TestEqual(TEXT("And end"), Test.Count<AMageSpores>(), 0);
		const float After = Life(Mage);
		Test.Advance(1.0f);
		TestTrue(TEXT("Without killing on their own"), Life(Mage) >= After && Mage->IsAlive());
	}

	// The salamander goes past, and its trail hurts whoever steps on it
	{
		FTestWorld Test;
		Test.AddFloor();
		AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
		AMageSalamander* Salamander = Test.SpawnWalking<AMageSalamander>(700.0f, 0.0f);
		bool bPassed = false;
		for (int32 Step = 0; Step < 50 && !bPassed; ++Step)
		{
			Test.Advance(0.1f);
			bPassed = Salamander->GetActorLocation().X < -200.0;
		}
		TestTrue(TEXT("Runs past the player"), bPassed);
		TestTrue(TEXT("Leaves several flames"), Test.Count<AMageFlames>() >= 3);
		Salamander->Destroy();
		Test.Advance(4.0f);
		TestEqual(TEXT("Which go out"), Test.Count<AMageFlames>(), 0);

		// Two at once hurt the same as one: 10 per second, and none to monsters
		MageCombat::HealFully(Mage);
		AMageSlime* Slime = Test.SpawnWalking<AMageSlime>(1500.0f, 0.0f);
		Slime->SetActorTickEnabled(false);
		AMageHazard::Leave(AMageFlames::StaticClass(), Slime, Mage->GetActorLocation() - FVector(0.0f, 0.0f, 90.0f), 10.0f, 75.0f);
		AMageHazard::Leave(AMageFlames::StaticClass(), Slime, Mage->GetActorLocation() - FVector(0.0f, 0.0f, 90.0f), 10.0f, 75.0f);
		AMageHazard::Leave(AMageFlames::StaticClass(), Slime, Slime->GetActorLocation(), 10.0f, 75.0f);
		Test.Advance(5.0f);
		const float Lost = 100.0f - Life(Mage);
		TestTrue(FString::Printf(TEXT("Does not add up: %.0f lost"), Lost), Lost >= 25.0f && Lost <= 45.0f);
		TestEqual(TEXT("Monsters do not burn"), Life(Slime), 60.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageTravelTest, "Mage.Travel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageTravelTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMagePortal* City = Test.World->SpawnActor<AMagePortal>(FVector(300.0f, 0.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f));
	AMageHuntingZone* Zones[2];
	AMagePortal* Entrances[2];
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector Place(3500.0f, Index == 0 ? -3000.0f : 3000.0f, 0.0f);
		Entrances[Index] = Test.World->SpawnActor<AMagePortal>(Place, FRotator::ZeroRotator);
		Entrances[Index]->Destination = City;
		Zones[Index] = Test.World->SpawnActor<AMageHuntingZone>(Index == 0 ? AMageHuntingZone::StaticClass() : AMageCaveZone::StaticClass(), Place, FRotator::ZeroRotator);
		Zones[Index]->Extent = FVector(1000.0f, 1000.0f, 500.0f);
		Zones[Index]->Entrance = Entrances[Index];
	}

	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(-800.0f, 0.0f);
	const FVector Start = Mage->GetActorLocation();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	Player->PlayerState = State;
	Player->Possess(Mage);
	Player->ClientSetHUD_Implementation(AMageHUD::StaticClass());
	AMageHUD* HUD = Player->GetHUD<AMageHUD>();
	const auto IsIn = [&](int32 Index) { return Zones[Index]->Contains(Mage->GetActorLocation()); };

	Player->ServerTravelTo_Implementation(Zones[0]);
	TestFalse(TEXT("Not from far away"), IsIn(0));
	Player->Interact(City);
	Test.Advance(4.0f);
	TestTrue(TEXT("Walks to the portal and asks where to go"), City->IsInReach(Mage) && HUD->GetPanel() == EMagePanel::Travel);
	HUD->ClosePanel();
	Mage->SetActorLocation(FVector(300.0f, 0.0f, Start.Z));
	Test.Advance(0.1f);
	TestTrue(TEXT("Walking into it asks too, and does not travel"), HUD->GetPanel() == EMagePanel::Travel && !IsIn(0) && !IsIn(1));

	Player->ServerTravelTo_Implementation(Zones[1]);
	TestFalse(TEXT("The second one is closed at first"), IsIn(1));
	Player->ServerTravelTo_Implementation(Zones[0]);
	TestTrue(TEXT("The first one is always open"), IsIn(0));
	Player->ServerUsePortal_Implementation(Entrances[0]);
	TestTrue(TEXT("Its portal goes back with a click"), City->IsInReach(Mage));

	// Everything legendary of the first tier, but without the level
	const auto Wear = [State](EMageItemSlot Slot, EMageRarity Rarity, int32 Tier)
	{
		FMageItem Item;
		Item.Slot = Slot;
		Item.Rarity = Rarity;
		Item.Tier = Tier;
		Item.Level = 1;
		State->AddItem(Item);
		State->MoveItem(EMageStorage::Bag, State->GetBag().IndexOfByKey(Item), EMageStorage::Equipment);
	};
	for (int32 Index = 0; Index < MageItems::SlotCount; ++Index)
	{
		Wear(static_cast<EMageItemSlot>(Index), EMageRarity::Legendary, 1);
	}
	TestFalse(TEXT("The level is needed"), State->CanEnter(Zones[1]));
	State->AddExperience(100000, 10);
	TestTrue(TEXT("With both it opens"), State->CanEnter(Zones[1]));
	Wear(EMageItemSlot::Hat, EMageRarity::Epic, 1);
	TestTrue(TEXT("One epic piece closes it"), !State->CanEnter(Zones[1]) && State->CountPiecesFor(2) == MageItems::SlotCount - 1);
	Wear(EMageItemSlot::Hat, EMageRarity::Common, 2);
	TestTrue(TEXT("One of the new tier does not"), State->CanEnter(Zones[1]));
	Player->ServerTravelTo_Implementation(Zones[1]);
	TestTrue(TEXT("Travels to the second one"), IsIn(1));

	// The testing aids
	MageItems::SetEasyLoot(true);
	TestTrue(TEXT("Easy: everything drops, and from rare up"), MageItems::RollRarity(0.999f, 1.0f) == EMageRarity::Rare && MageItems::RollRarity(0.1f, 1.0f) == EMageRarity::Legendary);
	TestTrue(TEXT("Easy: except what gives nothing"), MageItems::RollRarity(0.0f, 0.0f) == EMageRarity::Count);
	TestEqual(TEXT("Easy: fusions never fail"), MageItems::GetFusionChance(EMageRarity::Epic, 1), 1.0f);
	TestEqual(TEXT("Easy: but legendary is still the highest"), MageItems::GetFusionChance(EMageRarity::Legendary, 1), 0.0f);
	MageItems::SetEasyLoot(false);

	AMagePlayerState* Newcomer = Test.World->SpawnActor<AMagePlayerState>();
	Player->PlayerState = Newcomer;
	Player->ReadyForTier(2);
	TestTrue(TEXT("ReadyForTier gives what is needed"), Newcomer->CanEnter(Zones[1]) && Newcomer->GetMageLevel() == 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageKingTest, "Mage.King", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageKingTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageKingSlime* King = Test.SpawnWalking<AMageKingSlime>(0.0f, 0.0f);
	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(900.0f, 0.0f);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	State->SetOwner(Player);
	Player->Possess(Mage);
	const auto Life = [](const AMageCharacterBase* Who) { return Who->GetAttributes()->GetHealth(); };
	const auto WaitForMark = [&Test]
	{
		for (int32 Step = 0; Step < 80 && Test.Count<AMageSlam>() == 0; ++Step) { Test.Advance(0.1f); }
	};

	// Everyone starts with a pet
	State->Restore(1, 0, EMageClass::Fire);
	Test.Advance(0.1f);
	TestEqual(TEXT("Starts with a pet"), Test.Count<AMagePet>(), 1);
	TestTrue(TEXT("The little slime"), State->GetPet() == EMagePetKind::LittleSlime && State->GetPets().Num() == 1);
	const AMagePet* Pet = *TActorIterator<AMagePet>(Test.World);
	const auto CountParts = [Pet] { TInlineComponentArray<UStaticMeshComponent*> Parts(Pet); return Parts.Num(); };
	TestEqual(TEXT("Without a crown"), CountParts(), 1);
	State->ChoosePet(EMagePetKind::KingSlime);
	TestTrue(TEXT("Cannot choose one they do not have"), State->GetPet() == EMagePetKind::LittleSlime);

	// The first jump is avoided by moving away, the second hits
	WaitForMark();
	TestEqual(TEXT("Marks where it will land"), Test.Count<AMageSlam>(), 1);
	const FVector Mark = TActorIterator<AMageSlam>(Test.World)->GetActorLocation();
	TestTrue(TEXT("On the player"), FVector::Dist2D(Mark, Mage->GetActorLocation()) < 5.0);
	Mage->SetActorLocation(Mage->GetActorLocation() + FVector(700.0f, 0.0f, 0.0f));
	Test.Advance(1.4f);
	TestTrue(TEXT("Lands on the mark"), FVector::Dist2D(Mark, King->GetActorLocation()) < 100.0);
	TestEqual(TEXT("Moving away avoids it"), Life(Mage), 100.0f);
	Test.Advance(0.5f);
	WaitForMark();
	Test.Advance(1.4f);
	TestTrue(TEXT("Staying hurts"), Life(Mage) <= 65.0f);

	// Cannot be thrown
	const FVector Before = King->GetActorLocation();
	MageCombat::Knockback(King, FVector::RightVector);
	Test.Advance(0.2f);
	TestTrue(TEXT("Too heavy to be thrown"), FMath::Abs(King->GetActorLocation().Y - Before.Y) < 40.0);

	const float Full = King->GetAttributes()->GetMaxHealth();
	MageCombat::ApplyInvulnerability(Mage, 100.0f);
	MageCombat::ApplyDamage(nullptr, King, Full * 0.3f);
	Test.Advance(0.2f);
	TestEqual(TEXT("Calls small slimes at three quarters"), Test.Count<AMageSmallSlime>(), 3);
	Test.Advance(0.5f);
	TestEqual(TEXT("Only once"), Test.Count<AMageSmallSlime>(), 3);

	// With nobody near, everything starts over
	const FVector Place = Mage->GetActorLocation();
	Mage->SetActorLocation(FVector(4900.0f, 4900.0f, Place.Z));
	Test.Advance(0.2f);
	TestEqual(TEXT("Recovers"), Life(King), Full);
	TestEqual(TEXT("Its slimes leave"), Test.Count<AMageSmallSlime>(), 0);

	Mage->SetActorLocation(King->GetActorLocation() + FVector(500.0f, 0.0f, 0.0f));
	MageCombat::ApplyDamage(nullptr, King, Full * 2.0f);
	TestFalse(TEXT("Dies"), King->IsAlive());
	TestTrue(TEXT("Gives its miniature"), State->HasPet(EMagePetKind::KingSlime));
	TestTrue(TEXT("Which comes out"), State->GetPet() == EMagePetKind::KingSlime);
	TestTrue(TEXT("The first one is kept"), State->HasPet(EMagePetKind::LittleSlime));
	TestEqual(TEXT("One follows at a time"), Test.Count<AMagePet>(), 1);
	TestEqual(TEXT("Drops three pieces"), Test.Count<AMageLoot>(), 3);
	for (const AMageLoot* Loot : TActorRange<AMageLoot>(Test.World))
	{
		TestTrue(TEXT("All uncommon"), Loot->GetItem().Rarity == EMageRarity::Uncommon);
	}
	TestEqual(TEXT("200 XP"), State->GetMageLevel() * 1000 + State->GetExperience(), 3050);

	// The pet brings them, and only what belongs to its owner
	AMagePlayerController* Other = Test.World->SpawnActor<AMagePlayerController>();
	AMageLoot::Drop(Other, State->GetEquipment()[0], Mage->GetActorLocation());
	Test.Advance(4.0f);
	TestEqual(TEXT("The pet collects"), Test.Count<AMageLoot>(), 1);
	TestFalse(TEXT("Into the bag of its owner"), State->GetBag()[2].IsEmpty());
	TestEqual(TEXT("Body and crown"), CountParts(), 7);
	const FVector Size = Pet->GetComponentsBoundingBox(true).GetSize();
	TestTrue(TEXT("In miniature"), Size.X > 30.0 && Size.X < 80.0 && Size.Z > 20.0 && Size.Z < 80.0);
	TestTrue(TEXT("And comes back"), FVector::Dist2D(Pet->GetActorLocation(), Mage->GetActorLocation()) < 150.0);

	State->UnlockPet(EMagePetKind::KingSlime);
	TestEqual(TEXT("Not twice"), State->GetPets().Num(), 2);
	State->ChoosePet(EMagePetKind::LittleSlime);
	Test.Advance(0.1f);
	TestEqual(TEXT("Changes for another"), CountParts(), 1);
	TestEqual(TEXT("Still only one"), Test.Count<AMagePet>(), 1);
	Mage->SetActorLocation(FVector(-4000.0f, 0.0f, 100.0f));
	Test.Advance(0.1f);
	TestTrue(TEXT("Follows through portals"), FVector::Dist2D(Pet->GetActorLocation(), Mage->GetActorLocation()) < 200.0);
	FMageItem Item;
	Item.Level = 1;

	// It only brings what its owner wants, besides the food
	TestTrue(TEXT("Everything, at first"), State->GetPetFilter() == EMageRarity::Common);
	Player->ServerSetPetFilter_Implementation(EMageRarity::Rare);
	Player->ServerSetPetFilter_Implementation(EMageRarity::Count);
	TestTrue(TEXT("Not a rarity that does not exist"), State->GetPetFilter() == EMageRarity::Rare);
	const FVector Near = Mage->GetActorLocation() + FVector(300.0f, 0.0f, -90.0f);
	const auto DropOf = [&](EMageRarity Rarity) { FMageItem Piece = Item; Piece.Rarity = Rarity; return TWeakObjectPtr<AMageLoot>(AMageLoot::Drop(Player, Piece, Near)); };
	const TWeakObjectPtr<AMageLoot> Worse = DropOf(EMageRarity::Uncommon);
	const TWeakObjectPtr<AMageLoot> Same = DropOf(EMageRarity::Rare);
	const TWeakObjectPtr<AMageLoot> Better = DropOf(EMageRarity::Epic);
	const TWeakObjectPtr<AMageLoot> Meat = AMageLoot::Drop(Player, EMageFood::RawMeat, Near);
	Test.Advance(3.0f);
	TestTrue(TEXT("Leaves the worse one"), Worse.IsValid());
	TestFalse(TEXT("Brings the one of that rarity"), Same.IsValid());
	TestFalse(TEXT("And the better one"), Better.IsValid());
	TestFalse(TEXT("And the food"), Meat.IsValid());
	State->SetPetFilter(EMageRarity::Common);
	Test.Advance(3.0f);
	TestFalse(TEXT("Until they want it"), Worse.IsValid());

	while (State->AddItem(Item)) {}
	AMageLoot::Drop(Player, Item, Near);
	Test.Advance(2.0f);
	TestEqual(TEXT("Leaves it if the bag is full"), Test.Count<AMageLoot>(), 2);
	State->Destroy();
	Test.Advance(0.1f);
	TestEqual(TEXT("Leaves with its player"), Test.Count<AMagePet>(), 0);

	// In its zone it takes a while to come back
	FTestWorld Hunt;
	Hunt.AddFloor();
	AMageHuntingZone* Zone = Hunt.World->SpawnActor<AMageHuntingZone>(FVector::ZeroVector, FRotator::ZeroRotator);
	Zone->Enemies.Reset();
	Zone->Animals.Reset();
	Zone->BossRespawnTime = 5.0f;
	AMageCharacter* Hunter = Hunt.SpawnWalking<AMageCharacter>(-2000.0f, 0.0f);
	Hunt.Advance(2.0f);
	TestEqual(TEXT("The king is in its place"), Hunt.Count<AMageKingSlime>(), 1);
	AMageKingSlime* First = *TActorIterator<AMageKingSlime>(Hunt.World);
	MageCombat::ApplyDamage(nullptr, First, 10000.0f);
	Hunt.Advance(3.0f);
	TestEqual(TEXT("Not right away"), Hunt.Count<AMageKingSlime>(), 0);
	Hunt.Advance(5.0f);
	TestEqual(TEXT("But it comes back"), Hunt.Count<AMageKingSlime>(), 1);
	TestTrue(TEXT("The hunter was never in danger"), Hunter->IsAlive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageFoodTest, "Mage.Food", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageFoodTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);
	const auto Life = [](const AMageCharacterBase* Who) { return Who->GetAttributes()->GetHealth(); };

	// Harmless, and they run away when hurt
	AMagePig* Pig = Test.SpawnWalking<AMagePig>(150.0f, 0.0f);
	AMageChicken* Chicken = Test.SpawnWalking<AMageChicken>(0.0f, 100.0f);
	Test.Advance(3.0f);
	TestEqual(TEXT("They do not hurt"), Life(Mage), 100.0f);
	Pig->SetActorLocation(FVector(200.0f, 0.0f, Pig->GetActorLocation().Z));
	MageCombat::ApplyDamage(Mage, Pig, 10.0f);
	Test.Advance(2.0f);
	TestTrue(TEXT("Runs away"), Pig->GetActorLocation().X > 500.0);

	// Each gives its own ingredient, which does not need room in the bag
	FMageItem Item;
	Item.Level = 1;
	while (State->AddItem(Item)) {}
	MageCombat::ApplyDamage(Mage, Pig, 1000.0f);
	MageCombat::ApplyDamage(Mage, Chicken, 1000.0f);
	TestEqual(TEXT("Two ingredients on the ground"), Test.Count<AMageLoot>(), 2);
	TArray<AMageLoot*> Ground;
	for (AMageLoot* Loot : TActorRange<AMageLoot>(Test.World)) { Ground.Add(Loot); }
	for (AMageLoot* Loot : Ground)
	{
		Mage->SetActorLocation(Loot->GetActorLocation() + FVector(0.0f, 0.0f, 100.0f));
		Player->ServerPickUp_Implementation(Loot);
	}
	TestEqual(TEXT("Raw chicken"), State->GetFood(EMageFood::RawChicken), 1);
	TestEqual(TEXT("Raw meat"), State->GetFood(EMageFood::RawMeat), 1);
	TestEqual(TEXT("Animals give no experience"), State->GetExperience(), 0);

	// Cooking
	Mage->SetActorLocation(FVector(0.0f, 0.0f, 100.0f));
	TestFalse(TEXT("One is not enough"), State->Cook(EMageFood::GrilledMeat));
	State->AddFood(EMageFood::RawMeat, 4);
	Player->ServerCook_Implementation(EMageFood::GrilledMeat);
	TestEqual(TEXT("Only next to a station"), State->GetFood(EMageFood::GrilledMeat), 0);
	Test.World->SpawnActor<AMageCookingStation>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerCook_Implementation(EMageFood::GrilledMeat);
	Player->ServerCook_Implementation(EMageFood::GrilledMeat);
	Player->ServerCook_Implementation(EMageFood::GrilledMeat);
	TestEqual(TEXT("Two dishes"), State->GetFood(EMageFood::GrilledMeat), 2);
	TestEqual(TEXT("And one left over"), State->GetFood(EMageFood::RawMeat), 1);
	TestEqual(TEXT("Cooking teaches"), State->GetTrade(EMageTrade::Cooking).Experience, 30);
	TestFalse(TEXT("Raw food is not a recipe"), State->Cook(EMageFood::RawMeat));

	// Eating
	Mage->Eat();
	TestEqual(TEXT("Not wasted with full life"), State->GetFood(EMageFood::GrilledMeat), 2);
	MageCombat::ApplyDamage(nullptr, Mage, 60.0f);
	Mage->Eat();
	TestEqual(TEXT("Spends one"), State->GetFood(EMageFood::GrilledMeat), 1);
	Test.Advance(2.5f);
	TestTrue(TEXT("Little by little"), FMath::Abs(Life(Mage) - 55.0f) < 2.5f);
	Mage->Eat();
	TestEqual(TEXT("Not again so soon"), State->GetFood(EMageFood::GrilledMeat), 1);
	Test.Advance(3.0f);
	TestTrue(TEXT("30 % in total"), FMath::Abs(Life(Mage) - 70.0f) < 0.1f);
	Test.Advance(24.0f);
	TestTrue(TEXT("Nothing more"), FMath::Abs(Life(Mage) - 70.0f) < 0.1f);
	Test.Advance(1.0f);
	Mage->Eat();
	TestEqual(TEXT("After 30 seconds"), State->GetFood(EMageFood::GrilledMeat), 0);

	// A better cook recovers more: level 11 is 40 %
	Test.Advance(31.0f);
	while (State->GetTrade(EMageTrade::Cooking).Level < 11)
	{
		if (!State->Cook(EMageFood::GrilledMeat))
		{
			State->AddFood(EMageFood::RawMeat, 2);
		}
		if (State->GetFood(EMageFood::GrilledMeat) > 50)
		{
			State->TakeDish();
		}
	}
	MageCombat::ApplyDamage(nullptr, Mage, Life(Mage) - 20.0f);
	Mage->Eat();
	Test.Advance(6.0f);
	TestTrue(TEXT("40 % at level 11"), FMath::Abs(Life(Mage) - 60.0f) < 0.1f);

	State->AddFood(EMageFood::RawChicken, 98);
	TestFalse(TEXT("Up to 99"), State->AddFood(EMageFood::RawChicken, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageShopTest, "Mage.Shop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageShopTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);

	// Monsters give half of their experience, also to those who no longer learn from them
	const auto Kill = [&Test]<typename T>(T*, int32 Tier, int32 MaxLevel)
	{
		T* Enemy = Test.Spawn<T>(FVector(0.0f, 300.0f, 0.0f));
		Enemy->JoinZone(Tier, MaxLevel);
		MageCombat::ApplyDamage(nullptr, Enemy, 100000.0f);
	};
	TestEqual(TEXT("Starts with nothing"), State->GetGold(), 0);
	Kill(static_cast<AMageSlime*>(nullptr), 1, 10);
	TestEqual(TEXT("Gold of a slime"), State->GetGold(), 5);
	Kill(static_cast<AMageSlime*>(nullptr), 2, 1);
	TestEqual(TEXT("Three times as much in tier 2, without giving experience"), State->GetGold(), 20);
	TestEqual(TEXT("Only the first one taught"), State->GetExperience(), 10);
	Kill(static_cast<AMageChicken*>(nullptr), 1, 10);
	TestEqual(TEXT("Animals have none"), State->GetGold(), 20);

	// Buying
	Player->ServerBuy_Implementation(EMageFood::RoastChicken);
	TestEqual(TEXT("Only next to the shop"), State->GetFood(EMageFood::RoastChicken), 0);
	Test.World->SpawnActor<AMageShop>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerBuy_Implementation(EMageFood::RawChicken);
	Player->ServerBuy_Implementation(static_cast<EMageFood>(200));
	TestEqual(TEXT("Only sells dishes"), State->GetGold(), 20);
	Player->ServerBuy_Implementation(EMageFood::RoastChicken);
	TestEqual(TEXT("Has the dish"), State->GetFood(EMageFood::RoastChicken), 1);
	TestEqual(TEXT("And paid for it"), State->GetGold(), 0);
	Player->ServerBuy_Implementation(EMageFood::RoastChicken);
	TestEqual(TEXT("Not without gold"), State->GetFood(EMageFood::RoastChicken), 1);
	State->AddGold(100);
	State->AddFood(EMageFood::RoastChicken, MageFood::MaxAmount - 1);
	TestFalse(TEXT("Not if they cannot carry it"), State->Buy(EMageFood::RoastChicken));
	TestEqual(TEXT("Which costs nothing"), State->GetGold(), 100);

	// Selling
	FMageItem Staff;
	Staff.Level = 1;
	FMageItem Better = Staff;
	Better.Rarity = EMageRarity::Legendary;
	Better.Tier = 2;
	Better.Level = 10;
	TestEqual(TEXT("Price of a common piece"), MageItems::GetPrice(Staff), 5);
	TestEqual(TEXT("Price of one of the best"), MageItems::GetPrice(Better), 1710);
	TestEqual(TEXT("Price of raw resources"), MageItems::GetPrice(FMageItem::MakeStack(EMageResource::Hide, 1, 50)), 50);
	TestEqual(TEXT("Price of refined resources"), MageItems::GetPrice(FMageItem::MakeStack(EMageResource::Ingot, 3, 10)), 200);
	TestEqual(TEXT("An empty space is worth nothing"), MageItems::GetPrice(FMageItem()), 0);

	State->AddItem(Staff);
	State->AddItem(FMageItem::MakeStack(EMageResource::Ore, 1, 30));
	Player->ServerSell_Implementation(0, Better);
	TestEqual(TEXT("Not if it is another piece"), State->GetGold(), 100);
	Player->ServerSell_Implementation(0, Staff);
	TestTrue(TEXT("Sells the piece"), State->GetBag()[0].IsEmpty() && State->GetGold() == 105);
	Player->ServerSell_Implementation(0, Staff);
	TestEqual(TEXT("Only once"), State->GetGold(), 105);
	Player->ServerSell_Implementation(0, FMageItem());
	Player->ServerSell_Implementation(-1, Staff);
	TestEqual(TEXT("Nothing where there is nothing"), State->GetGold(), 105);
	Player->ServerSell_Implementation(1, State->GetBag()[1]);
	TestTrue(TEXT("Sells the whole stack"), State->GetBag()[1].IsEmpty() && State->GetGold() == 135);
	State->AddItem(Staff);
	Mage->SetActorLocation(FVector(-2000.0f, 0.0f, 0.0f));
	Player->ServerSell_Implementation(0, Staff);
	TestEqual(TEXT("Selling is also only next to the shop"), State->GetGold(), 135);

	// Kept with the rest of the progress
	const auto Restore = [&Test](int32 Gold)
	{
		AMagePlayerState* Saved = Test.World->SpawnActor<AMagePlayerState>();
		Saved->Restore(1, 0, EMageClass::Fire, {}, {}, {}, {}, {}, EMagePetKind::LittleSlime, {}, Gold);
		return Saved;
	};
	TestEqual(TEXT("Restored"), Restore(135)->GetGold(), 135);
	TestEqual(TEXT("Never negative"), Restore(-5)->GetGold(), 0);
	AMagePlayerState* Rich = Restore(MAX_int32);
	Rich->AddGold(MAX_int32);
	TestEqual(TEXT("Up to a maximum"), Rich->GetGold(), AMagePlayerState::MaxGold);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageExperienceTest, "Mage.Experience", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageExperienceTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMagePlayerState* States[4];
	AMageCharacter* Mages[4];
	const float Places[] = { 0.0f, 2000.0f, 4000.0f, 500.0f };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Mages[Index] = Test.Spawn<AMageCharacter>(FVector(Places[Index], 0.0f, 0.0f));
		States[Index] = Test.World->SpawnActor<AMagePlayerState>();
		Mages[Index]->SetPlayerState(States[Index]);
	}
	Mages[3]->Die();

	const auto Kill = [&Test]<typename T>(T*, int32 MaxLevel)
	{
		T* Enemy = Test.Spawn<T>(FVector(0.0f, 300.0f, 0.0f));
		Enemy->MaxPlayerLevel = MaxLevel;
		MageCombat::ApplyDamage(nullptr, Enemy, 10000.0f);
		// Hitting the body again gives nothing more
		MageCombat::ApplyDamage(nullptr, Enemy, 10000.0f);
	};

	Kill(static_cast<AMageSlime*>(nullptr), 10);
	TestEqual(TEXT("Experience of a slime"), States[0]->GetExperience(), 10);
	TestEqual(TEXT("The teammate gets the same, not a part"), States[1]->GetExperience(), 10);
	TestEqual(TEXT("Nothing for those far away"), States[2]->GetExperience(), 0);
	TestEqual(TEXT("Nothing for the dead"), States[3]->GetExperience(), 0);

	Kill(static_cast<AMageBat*>(nullptr), 10);
	Kill(static_cast<AMageGoblin*>(nullptr), 10);
	TestEqual(TEXT("Still level 1"), States[0]->GetMageLevel(), 1);
	Kill(static_cast<AMageBeetle*>(nullptr), 10);
	TestEqual(TEXT("Level 2 at 50"), States[0]->GetMageLevel(), 2);
	TestEqual(TEXT("The rest is kept"), States[0]->GetExperience(), 6);

	// 100 for level 3 and 150 for level 4
	States[0]->AddExperience(244, 10);
	TestEqual(TEXT("Several levels at once"), States[0]->GetMageLevel(), 4);
	TestEqual(TEXT("Exact amount"), States[0]->GetExperience(), 0);

	States[0]->AddExperience(100000, 10);
	TestEqual(TEXT("Stops at the maximum of the zone"), States[0]->GetMageLevel(), 10);
	Kill(static_cast<AMageSlime*>(nullptr), 10);
	TestEqual(TEXT("Nothing more in this zone"), States[0]->GetExperience(), 0);
	Kill(static_cast<AMageSlime*>(nullptr), 20);
	TestEqual(TEXT("But the next zone still counts"), States[0]->GetExperience(), 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageManaTest, "Mage.Mana", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageManaTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->Possess(Mage);
	const auto Mana = [&] { return Mage->GetAttributes()->GetMana(); };
	const auto SetMana = [&](float Value) { Mage->GetAbilitySystemComponent()->SetNumericAttributeBase(UMageAttributeSet::GetManaAttribute(), Value); };

	TestEqual(TEXT("Starts full"), Mana(), 100.0f);
	Mage->ActivateSlot(EMageAbilitySlot::Basic);
	TestEqual(TEXT("Cost of the basic"), Mana(), 98.0f);
	Mage->ActivateSlot(EMageAbilitySlot::Strong);
	TestEqual(TEXT("Cost of the strong"), Mana(), 83.0f);
	Mage->ActivateSlot(EMageAbilitySlot::Area);
	TestEqual(TEXT("Cost of the area"), Mana(), 58.0f);
	Mage->ActivateSlot(EMageAbilitySlot::Area);
	TestEqual(TEXT("On cooldown it costs nothing"), Mana(), 58.0f);
	Mage->ActivateSlot(EMageAbilitySlot::Ultimate);
	TestEqual(TEXT("Cost of the ultimate"), Mana(), 8.0f);

	Test.Advance(4.0f);
	TestTrue(FString::Printf(TEXT("Recovers 8 per second (%.1f)"), Mana()), FMath::IsNearlyEqual(Mana(), 40.0f, 3.0f));

	SetMana(10.0f);
	TestFalse(TEXT("Not enough for the strong"), Mage->ActivateSlot(EMageAbilitySlot::Strong));
	TestEqual(TEXT("Failing costs nothing"), Mana(), 10.0f);
	float Duration;
	TestEqual(TEXT("And does not start the cooldown"), Mage->GetSlotCooldown(EMageAbilitySlot::Strong, Duration), 0.0f);

	Test.Advance(15.0f);
	TestEqual(TEXT("Stops when full"), Mana(), 100.0f);

	// Holding the basic must never leave a mage unable to attack
	int32 Casts = 0;
	SetMana(5.0f);
	for (int32 Step = 0; Step < 600; ++Step)
	{
		Casts += Mage->ActivateSlot(EMageAbilitySlot::Basic);
		Test.Advance(1.0f / 60.0f);
	}
	TestTrue(FString::Printf(TEXT("The basic can be repeated forever (%d)"), Casts), Casts >= 22);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageStatsTest, "Mage.Stats", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageStatsTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	Mage->SetPlayerState(State);
	const UMageAttributeSet* Attributes = Mage->GetAttributes();

	MageCombat::ApplyDamage(nullptr, Mage, 30.0f);
	State->AddExperience(50, 10);
	TestEqual(TEXT("Life at level 2"), Attributes->GetMaxHealth(), 105.0f);
	TestEqual(TEXT("Mana at level 2"), Attributes->GetMaxMana(), 105.0f);
	TestEqual(TEXT("Leveling up only adds what was gained"), Attributes->GetHealth(), 75.0f);

	State->AddExperience(100000, 10);
	TestEqual(TEXT("Life at level 10"), Attributes->GetMaxHealth(), 145.0f);
	TestEqual(TEXT("Mana at level 10"), Attributes->GetMaxMana(), 145.0f);

	// What the player had saved. It comes from a file of theirs, so it may be wrong
	AMagePlayerState* Saved = Test.World->SpawnActor<AMagePlayerState>();
	TestFalse(TEXT("Not restored yet"), Saved->IsRestored());
	Saved->Restore(-3, 999999, static_cast<EMageClass>(200));
	TestEqual(TEXT("Level corrected"), Saved->GetMageLevel(), 1);
	TestEqual(TEXT("Experience corrected"), Saved->GetExperience(), 49);
	TestTrue(TEXT("Class corrected"), Saved->GetBuild() == FMageBuild(EMageClass::Fire));
	Saved->Restore(50, 0, EMageClass::Ice);
	TestEqual(TEXT("Only once"), Saved->GetMageLevel(), 1);

	AMagePlayerState* Owner = Test.World->SpawnActor<AMagePlayerState>();
	Owner->Restore(1, 0, EMageClass::Fire, {}, {}, {}, {}, { EMagePetKind::KingSlime, EMagePetKind::KingSlime, static_cast<EMagePetKind>(200) }, EMagePetKind::KingSlime,
		{}, 0, EMageRarity::Epic);
	TestEqual(TEXT("Pets corrected"), Owner->GetPets().Num(), 2);
	TestTrue(TEXT("Same pet as before"), Owner->GetPet() == EMagePetKind::KingSlime);
	TestTrue(TEXT("And the same filter"), Owner->GetPetFilter() == EMageRarity::Epic);
	AMagePlayerState* Strange = Test.World->SpawnActor<AMagePlayerState>();
	Strange->Restore(1, 0, EMageClass::Fire, {}, {}, {}, {}, {}, EMagePetKind::LittleSlime, {}, 0, static_cast<EMageRarity>(200));
	TestTrue(TEXT("Filter corrected"), Strange->GetPetFilter() == EMageRarity::Common);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageLootTest, "Mage.Loot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageLootTest::RunTest(const FString& Parameters)
{
	const FNormalLoot NormalLoot;
	// Rarer means less likely, and common monsters only drop the two worst
	int32 Found[static_cast<int32>(EMageRarity::Count) + 1] = {};
	for (int32 Step = 0; Step < 10000; ++Step)
	{
		++Found[static_cast<int32>(MageItems::RollRarity((Step + 0.5f) / 10000.0f, 1.0f))];
	}
	TestTrue(TEXT("Common 20 %"), FMath::Abs(Found[0] - 2000) <= 1);
	TestTrue(TEXT("Uncommon 10 %"), FMath::Abs(Found[1] - 1000) <= 1);
	TestEqual(TEXT("No rare"), Found[2], 0);
	TestEqual(TEXT("No epic"), Found[3], 0);
	TestEqual(TEXT("No legendary"), Found[4], 0);

	FTestWorld Test;
	AMageCharacter* Mages[2];
	AMagePlayerState* States[2];
	AMagePlayerController* Players[2];
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Mages[Index] = Test.Spawn<AMageCharacter>(FVector(Index * 300.0f, 0.0f, 0.0f));
		States[Index] = Test.World->SpawnActor<AMagePlayerState>();
		Players[Index] = Test.World->SpawnActor<AMagePlayerController>();
		Players[Index]->SetAsLocalPlayerController();
		Players[Index]->PlayerState = States[Index];
		Players[Index]->Possess(Mages[Index]);
	}

	FMageItem Item;
	Item.Slot = EMageItemSlot::Boots;
	Item.Rarity = EMageRarity::Rare;
	Item.Level = 3;
	AMageLoot* Loot = AMageLoot::Drop(Players[0], Item, FVector(1000.0f, 0.0f, 0.0f));
	auto Click = [&](int32 Index) { Players[Index]->ServerPickUp_Implementation(Loot); Test.Advance(0.1f); };
	Mages[1]->SetActorLocation(FVector(1000.0f, 100.0f, 0.0f));
	Click(1);
	TestEqual(TEXT("Nobody takes what belongs to another"), Test.Count<AMageLoot>(), 1);
	Click(0);
	TestEqual(TEXT("Not from far away"), Test.Count<AMageLoot>(), 1);
	Mages[0]->SetActorLocation(FVector(1000.0f, 0.0f, 0.0f));
	Test.Advance(0.5f);
	TestEqual(TEXT("Not by walking over it"), Test.Count<AMageLoot>(), 1);
	Click(0);
	TestEqual(TEXT("Picked up with a click"), Test.Count<AMageLoot>(), 0);
	TestTrue(TEXT("In the bag of its owner"), States[0]->GetBag()[0] == Item);
	TestTrue(TEXT("And not in the other one"), States[1]->GetBag()[0].IsEmpty());

	while (States[0]->AddItem(Item)) {}
	Loot = AMageLoot::Drop(Players[0], Item, FVector(1000.0f, 0.0f, 0.0f));
	Click(0);
	TestEqual(TEXT("Stays on the ground if the bag is full"), Test.Count<AMageLoot>(), 1);
	States[0]->DestroyItem(7);
	Click(0);
	TestEqual(TEXT("Until there is room"), Test.Count<AMageLoot>(), 0);

	// Monsters: each player rolls separately
	States[0]->AddExperience(100000, 10);
	for (int32 Index = 0; Index < 400; ++Index)
	{
		AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector(0.0f, 1000.0f, 0.0f));
		Slime->Tier = 2;
		MageCombat::ApplyDamage(nullptr, Slime, 1000.0f);
	}
	int32 Drops[2] = {};
	for (const AMageLoot* Drop : TActorRange<AMageLoot>(Test.World))
	{
		++Drops[Drop->GetOwner() == Players[1]];
		TestTrue(TEXT("At most uncommon"), Drop->GetItem().Rarity <= EMageRarity::Uncommon);
		TestTrue(TEXT("Level 1, of the tier of the zone"), Drop->GetItem().Level == 1 && Drop->GetItem().Tier == 2);
	}
	// 120 expected for each. The margin makes a failure by chance practically impossible
	for (const int32 Each : Drops)
	{
		TestTrue(FString::Printf(TEXT("About 30 %% of the monsters drop something (%d of 400)"), Each), Each > 70 && Each < 175);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageFusionTest, "Mage.Fusion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageFusionTest::RunTest(const FString& Parameters)
{
	const FNormalLoot NormalLoot;
	// The rarer, the harder, and crafting levels help
	for (int32 Rarity = 0; Rarity < 3; ++Rarity)
	{
		TestTrue(TEXT("Rarer is harder"), MageItems::GetFusionChance(static_cast<EMageRarity>(Rarity), 1) > MageItems::GetFusionChance(static_cast<EMageRarity>(Rarity + 1), 1));
	}
	TestTrue(TEXT("Levels help"), FMath::IsNearlyEqual(MageItems::GetFusionChance(EMageRarity::Epic, 11), 0.35f, 0.001f));
	TestEqual(TEXT("Never above 100 %"), MageItems::GetFusionChance(EMageRarity::Common, 20), 1.0f);

	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);

	auto Make = [](EMageItemSlot Slot, EMageRarity Rarity, int32 Level) { FMageItem Item; Item.Slot = Slot; Item.Rarity = Rarity; Item.Level = Level; return Item; };
	auto CountPieces = [State] { int32 Total = 0; for (const FMageItem& Item : State->GetBag()) { Total += !Item.IsEmpty(); } return Total; };
	const FMageItem Main = Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 5);
	State->AddItem(Main);
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 9));
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 1));
	State->AddItem(Make(EMageItemSlot::ManaRing, EMageRarity::Uncommon, 1));
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Common, 1));
	TestFalse(TEXT("Other pieces and rarities do not count"), State->Fuse(0, false, { 1, 2, 3 }, 0.0f).IsSet() || State->Fuse(0, false, { 1, 2, 4 }, 0.0f).IsSet());
	TestEqual(TEXT("And nothing is spent"), CountPieces(), 5);
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 2));
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 3));

	TestFalse(TEXT("Not the main one"), State->CanFuse(0, false, { 0, 1, 2 }));
	TestFalse(TEXT("Not twice the same"), State->CanFuse(0, false, { 1, 2, 2 }));
	TestFalse(TEXT("Not fewer"), State->CanFuse(0, false, { 1, 2 }));
	TestFalse(TEXT("Not more"), State->CanFuse(0, false, { 1, 2, 5, 6 }));
	TestFalse(TEXT("Not out of the bag"), State->CanFuse(0, false, { 1, 2, 999 }) || State->CanFuse(0, false, { 1, 2, INDEX_NONE }));
	TestTrue(TEXT("Three of the same kind and rarity"), State->CanFuse(0, false, { 2, 5, 6 }));

	// Placing them at the station: first the main one
	FActorSpawnParameters Owned;
	Owned.Owner = Player;
	AMageHUD* HUD = Test.World->SpawnActor<AMageHUD>(Owned);
	const TArray<int32> Nothing = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
	HUD->PlacePiece(0, false);
	TestTrue(TEXT("The first one is the main one"), HUD->GetMainIndex() == 0 && HUD->GetMaterials() == Nothing);
	HUD->PlacePiece(3, false);
	TestTrue(TEXT("Another kind is not a material"), HUD->GetMaterials() == Nothing);
	HUD->PlacePiece(2, false);
	HUD->PlacePiece(5, false);
	HUD->PlacePiece(6, false);
	HUD->PlacePiece(1, false);
	TestTrue(TEXT("The next three are materials"), HUD->GetMaterials() == TArray<int32>({ 2, 5, 6 }));
	HUD->PlacePiece(5, false);
	TestTrue(TEXT("Again takes it out"), HUD->GetMaterials() == TArray<int32>({ 2, INDEX_NONE, 6 }));
	HUD->SetMaterial(1, 6);
	TestTrue(TEXT("From one place to another"), HUD->GetMaterials() == TArray<int32>({ 2, 6, INDEX_NONE }));
	HUD->FollowMove(EMageStorage::Bag, 0, EMageStorage::Bag, 2);
	TestTrue(TEXT("They follow the pieces"), HUD->GetMainIndex() == 2 && HUD->GetMaterials() == TArray<int32>({ 0, 6, INDEX_NONE }));
	HUD->FollowMove(EMageStorage::Bag, 6, EMageStorage::Equipment, static_cast<int32>(EMageItemSlot::LifeRing));
	TestTrue(TEXT("What is worn is not a material"), HUD->GetMaterials() == TArray<int32>({ 0, INDEX_NONE, INDEX_NONE }));
	HUD->ChoosePiece(0, false);
	HUD->SetMaterial(0, 2);
	HUD->SetMaterial(1, 5);
	HUD->FollowSort();
	TArray<FMageItem> Sorted = State->GetBag();
	MageItems::Sort(Sorted);
	TestTrue(TEXT("Also when sorting"), Sorted[HUD->GetMainIndex()] == Main && Sorted[HUD->GetMaterials()[0]] == State->GetBag()[2] && Sorted[HUD->GetMaterials()[1]] == State->GetBag()[5]);
	HUD->ChoosePiece(INDEX_NONE, false);
	TestTrue(TEXT("Without a main one there are no materials"), HUD->GetMaterials() == Nothing);

	// To upgrade it is one piece and its resource
	State->AddItem(FMageItem::MakeStack(EMageResource::Ingot, 1, 10));
	State->AddItem(FMageItem::MakeStack(EMageResource::Planks, 1, 10));
	const int32 Ingots = State->GetBag().IndexOfByPredicate([](const FMageItem& Item) { return Item.IsStack() && Item.Resource == EMageResource::Ingot; });
	const int32 Planks = State->GetBag().IndexOfByPredicate([](const FMageItem& Item) { return Item.IsStack() && Item.Resource == EMageResource::Planks; });
	HUD->TogglePanel(EMagePanel::Upgrade);
	HUD->PlacePiece(Ingots, false);
	TestFalse(TEXT("First the piece"), HUD->IsResourcePlaced());
	HUD->PlacePiece(0, false);
	HUD->PlacePiece(Planks, false);
	TestTrue(TEXT("Not another resource"), HUD->GetMainIndex() == 0 && !HUD->IsResourcePlaced());
	HUD->PlacePiece(Ingots, false);
	TestTrue(TEXT("Its resource"), HUD->GetMainIndex() == 0 && HUD->IsResourcePlaced());
	HUD->PlacePiece(Ingots, false);
	TestFalse(TEXT("Taken out"), HUD->IsResourcePlaced());
	HUD->PlacePiece(Ingots, false);
	HUD->PlacePiece(1, false);
	TestTrue(TEXT("Another piece takes its place"), HUD->GetMainIndex() == 1 && !HUD->IsResourcePlaced());
	HUD->TogglePanel(EMagePanel::Fusion);
	TestTrue(TEXT("The piece stays in the other tab"), HUD->GetMainIndex() == 1 && HUD->GetMaterials() == Nothing);
	HUD->ClosePanel();
	TestEqual(TEXT("But not after closing"), HUD->GetMainIndex(), static_cast<int32>(INDEX_NONE));
	State->DestroyItem(Ingots);
	State->DestroyItem(Planks);

	// The server checks the station and that the pieces are the ones the player saw
	const TArray<int32> Materials = { 2, 5, 6 };
	const TArray<FMageItem> Spent = { State->GetBag()[2], State->GetBag()[5], State->GetBag()[6] };
	Player->ServerFuse_Implementation(0, false, Main, Materials, Spent);
	TestEqual(TEXT("Only next to a station"), CountPieces(), 7);
	Test.World->SpawnActor<AMageCraftingStation>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerFuse_Implementation(1, false, Main, Materials, Spent);
	TestEqual(TEXT("Only the piece that was seen"), CountPieces(), 7);
	Player->ServerFuse_Implementation(0, false, Main, { 1, 5, 6 }, Spent);
	Player->ServerFuse_Implementation(0, false, Main, Materials, {});
	TestEqual(TEXT("And only the materials that were seen"), CountPieces(), 7);

	TOptional<bool> Worked = State->Fuse(0, false, Materials, 0.71f);
	TestTrue(TEXT("Fails above 70 %"), Worked.IsSet() && !*Worked);
	TestTrue(TEXT("The main piece is kept"), State->GetBag()[0] == Main);
	TestEqual(TEXT("The three materials are lost"), CountPieces(), 4);
	TestEqual(TEXT("What was not chosen is kept"), State->GetBag()[1].Level, 9);
	TestEqual(TEXT("Failing also teaches"), State->GetTrade(EMageTrade::Crafting).Experience, 20);

	// A worn one improves in place, and its effect is noticed
	State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Equipment);
	const float LifeBefore = Mage->GetAttributes()->GetMaxHealth();
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 1));
	State->AddItem(Make(EMageItemSlot::LifeRing, EMageRarity::Uncommon, 1));
	TArray<int32> Rings;
	for (int32 Index = 0; Index < State->GetBag().Num(); ++Index)
	{
		if (State->IsFusionMaterial(static_cast<int32>(EMageItemSlot::LifeRing), true, Index))
		{
			Rings.Add(Index);
		}
	}
	Worked = State->Fuse(static_cast<int32>(EMageItemSlot::LifeRing), true, Rings, 0.69f);
	TestTrue(TEXT("Works below 70 %"), Worked.IsSet() && *Worked);
	const FMageItem& Ring = State->GetEquipment()[static_cast<int32>(EMageItemSlot::LifeRing)];
	TestTrue(TEXT("One rarity better, same level"), Ring == Make(EMageItemSlot::LifeRing, EMageRarity::Rare, 5));
	TestTrue(TEXT("More life"), Mage->GetAttributes()->GetMaxHealth() > LifeBefore);
	TestEqual(TEXT("Only what is not a material is left"), CountPieces(), 2);

	TArray<int32> Hats;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Hats.Add(State->GetBag().IndexOfByPredicate([](const FMageItem& Item) { return Item.IsEmpty(); }));
		State->AddItem(Make(EMageItemSlot::Hat, EMageRarity::Legendary, 1));
	}
	TestFalse(TEXT("Nothing above legendary"), State->Fuse(Hats[0], false, { Hats[1], Hats[2], Hats[3] }, 0.0f).IsSet());
	TestFalse(TEXT("Index out of range"), State->Fuse(99, true, { Hats[1], Hats[2], Hats[3] }, 0.0f).IsSet());

	FMageTradeProgress Progress;
	Progress.Add(50 + 100 + 30);
	TestTrue(TEXT("Level 3"), Progress.Level == 3 && Progress.Experience == 30);
	Progress.Add(1000000);
	TestTrue(TEXT("Up to the highest level"), Progress.Level == FMageTradeProgress::MaxLevel && Progress.Experience == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageEquipmentTest, "Mage.Equipment", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageEquipmentTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);
	const UMageAttributeSet* Attributes = Mage->GetAttributes();

	// Legendary of level 1: four times the base value
	const auto Wear = [&](EMageItemSlot Slot, EMageRarity Rarity = EMageRarity::Legendary, int32 Level = 1, int32 Tier = 1)
	{
		FMageItem Item;
		Item.Slot = Slot;
		Item.Rarity = Rarity;
		Item.Level = Level;
		Item.Tier = Tier;
		State->AddItem(Item);
		State->MoveItem(EMageStorage::Bag, State->GetBag().IndexOfByKey(Item), EMageStorage::Equipment);
	};
	const UMageAbility* Basic = MageClasses::GetInfo(EMageClass::Fire).Slots[0].Ability.GetDefaultObject();
	const UMageAbility* Area = MageClasses::GetInfo(EMageClass::Fire).Slots[2].Ability.GetDefaultObject();

	TestEqual(TEXT("No power without equipment"), State->GetPower(), 0);
	Wear(EMageItemSlot::Staff);
	TestEqual(TEXT("Staff: damage"), Basic->GetDamageFor(Mage), 24.0f);
	Wear(EMageItemSlot::Gloves);
	TestEqual(TEXT("Gloves: attack speed"), Basic->GetCooldownFor(Mage), 0.4f / 1.12f);
	TestEqual(TEXT("Gloves: only for the basic"), Area->GetCooldownFor(Mage), 8.0f);
	Wear(EMageItemSlot::Grimoire);
	TestEqual(TEXT("Grimoire: cooldown"), Area->GetCooldownFor(Mage), 8.0f * 0.92f);
	Wear(EMageItemSlot::Boots);
	TestEqual(TEXT("Boots: speed"), Mage->GetCharacterMovement()->MaxWalkSpeed, 540.0f);
	Wear(EMageItemSlot::ManaRing);
	TestEqual(TEXT("Mana ring"), Attributes->GetMaxMana(), 120.0f);
	Wear(EMageItemSlot::LifeRing);
	TestEqual(TEXT("Life ring"), Attributes->GetMaxHealth(), 120.0f);
	TestEqual(TEXT("Putting it on does not heal"), Attributes->GetHealth(), 100.0f);
	TestEqual(TEXT("Power is the sum"), State->GetPower(), 240);

	Wear(EMageItemSlot::Robe);
	MageCombat::ApplyDamage(nullptr, Mage, 50.0f);
	TestEqual(TEXT("Robe: takes less"), Attributes->GetHealth(), 54.0f);

	Mage->GetAbilitySystemComponent()->SetNumericAttributeBase(UMageAttributeSet::GetManaAttribute(), 0.0f);
	Wear(EMageItemSlot::Amulet);
	Test.Advance(5.0f);
	TestTrue(FString::Printf(TEXT("Amulet: recovers 9.6 per second (%.1f)"), Attributes->GetMana()), FMath::IsNearlyEqual(Attributes->GetMana(), 48.0f, 3.0f));

	// Critical hits: 8 % of them deal half as much again
	Wear(EMageItemSlot::Hat);
	int32 Criticals = 0;
	for (int32 Index = 0; Index < 1000; ++Index)
	{
		AMageSlime* Slime = Test.Spawn<AMageSlime>(FVector(5000.0f, 0.0f, 0.0f));
		MageCombat::ApplyDamage(Mage, Slime, 20.0f);
		Criticals += FMath::IsNearlyEqual(Slime->GetAttributes()->GetHealth(), 30.0f);
		Slime->Destroy();
	}
	TestTrue(FString::Printf(TEXT("Hat: critical hits (%d of 1000)"), Criticals), Criticals > 35 && Criticals < 140);

	// Changing one for another, and taking it off
	// A tier is worth ten levels
	Wear(EMageItemSlot::LifeRing, EMageRarity::Common, 1, 2);
	TestEqual(TEXT("The new one counts"), Attributes->GetMaxHealth(), 110.0f);
	TestTrue(TEXT("The old one is back in the bag"), State->GetBag()[0].Rarity == EMageRarity::Legendary && State->GetBag()[0].Slot == EMageItemSlot::LifeRing);
	State->MoveItem(EMageStorage::Equipment, static_cast<int32>(EMageItemSlot::LifeRing), EMageStorage::Bag);
	TestEqual(TEXT("Without it"), Attributes->GetMaxHealth(), 100.0f);
	TestTrue(TEXT("Its space is empty"), State->GetEquipment()[static_cast<int32>(EMageItemSlot::LifeRing)].IsEmpty());

	// On the body
	const UMageOutfit* Outfit = Mage->FindComponentByClass<UMageOutfit>();
	Test.Advance(0.1f);
	for (const EMageItemSlot Slot : { EMageItemSlot::Staff, EMageItemSlot::Grimoire, EMageItemSlot::Hat, EMageItemSlot::Robe, EMageItemSlot::Gloves, EMageItemSlot::Boots })
	{
		TestTrue(FString::Printf(TEXT("%s: seen on the body"), *MageItems::GetSlotName(Slot)), Outfit->CountParts(Slot) > 0);
	}
	TestEqual(TEXT("Accessories are not seen"), Outfit->CountParts(EMageItemSlot::Amulet), 0);
	const int32 HatParts = Outfit->CountParts(EMageItemSlot::Hat);
	Wear(EMageItemSlot::Hat, EMageRarity::Common);
	Test.Advance(0.1f);
	TestEqual(TEXT("Another hat replaces the one on the head"), Outfit->CountParts(EMageItemSlot::Hat), HatParts);
	State->MoveItem(EMageStorage::Equipment, static_cast<int32>(EMageItemSlot::Hat), EMageStorage::Bag);
	Test.Advance(0.1f);
	TestEqual(TEXT("Without a hat"), Outfit->CountParts(EMageItemSlot::Hat), 0);
	Wear(EMageItemSlot::Hat);

	// Indices sent by a client may be anything
	State->MoveItem(EMageStorage::Bag, -1, EMageStorage::Equipment);
	State->MoveItem(EMageStorage::Bag, 999, EMageStorage::Equipment);
	State->MoveItem(EMageStorage::Equipment, 200, EMageStorage::Bag);
	State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Stash, 999);
	State->MoveItem(static_cast<EMageStorage>(200), 0, static_cast<EMageStorage>(200), -5);
	State->DestroyItem(999);

	// From the file of the player
	AMagePlayerState* Saved = Test.World->SpawnActor<AMagePlayerState>();
	TArray<FMageItem> Broken = State->GetEquipment();
	Broken[0].Tier = 5000;
	Broken[3].Level = 5000;
	Broken[1].Slot = EMageItemSlot::Staff;
	Broken[2].Rarity = static_cast<EMageRarity>(77);
	Broken.SetNum(50);
	Saved->Restore(1, 0, EMageClass::Fire, State->GetBag(), Broken);
	TestTrue(TEXT("Impossible pieces are ignored"), Saved->GetEquipment()[0].IsEmpty() && Saved->GetEquipment()[1].IsEmpty() && Saved->GetEquipment()[2].IsEmpty());
	TestTrue(TEXT("The good ones are kept"), Saved->GetEquipment()[4] == State->GetEquipment()[4] && Saved->GetBag() == State->GetBag());
	TestEqual(TEXT("Too high a level is brought down"), Saved->GetEquipment()[3].Level, MageItems::MaxLevel);
	TestEqual(TEXT("And no extra space"), Saved->GetEquipment().Num(), MageItems::SlotCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageStashTest, "Mage.Stash", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageStashTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);

	auto Make = [](EMageItemSlot Slot, int32 Level, int32 Tier = 1) { FMageItem Item; Item.Slot = Slot; Item.Level = Level; Item.Tier = Tier; return Item; };
	const FMageItem Hat = Make(EMageItemSlot::Hat, 1);
	const FMageItem Ring = Make(EMageItemSlot::LifeRing, 1);
	const FMageItem BetterRing = Make(EMageItemSlot::LifeRing, 1, 2);
	const int32 RingSlot = static_cast<int32>(EMageItemSlot::LifeRing);
	State->AddItem(Hat);
	State->AddItem(Ring);
	State->AddItem(BetterRing);

	// Within the bag
	TestTrue(TEXT("To an empty space"), State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Bag, 7));
	TestTrue(TEXT("It leaves its space"), State->GetBag()[0].IsEmpty() && State->GetBag()[7] == Hat);
	TestTrue(TEXT("Onto another piece"), State->MoveItem(EMageStorage::Bag, 7, EMageStorage::Bag, 1));
	TestTrue(TEXT("They change places"), State->GetBag()[1] == Hat && State->GetBag()[7] == Ring);
	TestFalse(TEXT("Not onto itself"), State->MoveItem(EMageStorage::Bag, 1, EMageStorage::Bag, 1));
	TestFalse(TEXT("Nothing to move"), State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Bag, 5));

	// Worn: only in its slot, also when it is the other piece that would end up there
	TestFalse(TEXT("A hat is not a ring"), State->MoveItem(EMageStorage::Bag, 1, EMageStorage::Equipment, RingSlot));
	TestTrue(TEXT("Put on"), State->MoveItem(EMageStorage::Bag, 7, EMageStorage::Equipment, RingSlot));
	TestEqual(TEXT("It counts"), Mage->GetAttributes()->GetMaxHealth(), 105.0f);
	TestFalse(TEXT("Taking it off onto a hat"), State->MoveItem(EMageStorage::Equipment, RingSlot, EMageStorage::Bag, 1));
	TestTrue(TEXT("Taking it off onto another ring"), State->MoveItem(EMageStorage::Equipment, RingSlot, EMageStorage::Bag, 2));
	TestTrue(TEXT("Changes one for the other"), State->GetEquipment()[RingSlot] == BetterRing && State->GetBag()[2] == Ring);

	// The server checks that the stash is near and that the piece is the one the player saw
	Player->ServerMoveItem_Implementation(EMageStorage::Bag, 1, Hat, EMageStorage::Stash, INDEX_NONE);
	TestTrue(TEXT("Only next to the stash"), State->GetBag()[1] == Hat);
	AMageStashStation* Station = Test.World->SpawnActor<AMageStashStation>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerMoveItem_Implementation(EMageStorage::Bag, 1, Ring, EMageStorage::Stash, INDEX_NONE);
	TestTrue(TEXT("Only the piece that was seen"), State->GetBag()[1] == Hat);
	Player->ServerMoveItem_Implementation(EMageStorage::Bag, 1, Hat, EMageStorage::Stash, INDEX_NONE);
	TestTrue(TEXT("Stored in the first space"), State->GetBag()[1].IsEmpty() && State->GetStash()[0] == Hat);
	Player->ServerMoveItem_Implementation(EMageStorage::Equipment, RingSlot, BetterRing, EMageStorage::Stash, 39);
	TestTrue(TEXT("From what is worn to a chosen space"), State->GetEquipment()[RingSlot].IsEmpty() && State->GetStash()[39] == BetterRing);
	TestEqual(TEXT("It no longer counts"), Mage->GetAttributes()->GetMaxHealth(), 100.0f);

	AMagePlayerState* Saved = Test.World->SpawnActor<AMagePlayerState>();
	Saved->Restore(1, 0, EMageClass::Fire, {}, {}, {}, {}, {}, EMagePetKind::LittleSlime, State->GetStash());
	TestTrue(TEXT("It is restored"), Saved->GetStash() == State->GetStash());

	Station->Destroy();
	Player->ServerMoveItem_Implementation(EMageStorage::Stash, 0, Hat, EMageStorage::Bag, INDEX_NONE);
	TestTrue(TEXT("Nothing comes out from far away"), State->GetStash()[0] == Hat);
	Test.World->SpawnActor<AMageStashStation>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerMoveItem_Implementation(EMageStorage::Stash, 0, Hat, EMageStorage::Bag, INDEX_NONE);
	TestTrue(TEXT("Back in the bag"), State->GetStash()[0].IsEmpty() && State->GetBag()[0] == Hat);

	// Sorting: by kind, then rarity and then level, with the empty spaces at the end
	auto MakeRare = [Make](EMageItemSlot Slot, EMageRarity Rarity, int32 Level) { FMageItem Item = Make(Slot, Level); Item.Rarity = Rarity; return Item; };
	const TArray<FMageItem> Expected = {
		MakeRare(EMageItemSlot::Staff, EMageRarity::Common, 1),
		MakeRare(EMageItemSlot::Hat, EMageRarity::Epic, 2),
		MakeRare(EMageItemSlot::Hat, EMageRarity::Common, 9),
		MakeRare(EMageItemSlot::Hat, EMageRarity::Common, 4),
		MakeRare(EMageItemSlot::ManaRing, EMageRarity::Legendary, 10) };
	TArray<FMageItem> Mixed;
	Mixed.SetNum(MageItems::StashSize);
	const int32 Places[] = { 60, 99, 3, 41, 0 };
	for (int32 Index = 0; Index < Expected.Num(); ++Index)
	{
		Mixed[Places[Index]] = Expected[Index];
	}
	AMagePlayerState* Messy = Test.World->SpawnActor<AMagePlayerState>();
	Messy->Restore(1, 0, EMageClass::Fire, Mixed, State->GetEquipment(), {}, {}, {}, EMagePetKind::LittleSlime, Mixed);
	auto IsSorted = [&Expected](const TArray<FMageItem>& Items)
	{
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			if (!(Index < Expected.Num() ? Items[Index] == Expected[Index] : Items[Index].IsEmpty()))
			{
				return false;
			}
		}
		return true;
	};
	Messy->SortItems(EMageStorage::Stash);
	TestTrue(TEXT("Sorted, without losing any"), IsSorted(Messy->GetStash()) && Messy->GetStash().Num() == MageItems::StashSize);
	TestTrue(TEXT("The bag is sorted apart"), Messy->GetBag()[0] == Expected[4]);
	Messy->SortItems(EMageStorage::Bag);
	TestTrue(TEXT("And only what fits in it"), Messy->GetBag()[0] == Expected[2] && Messy->GetBag()[1] == Expected[3] && Messy->GetBag()[2] == Expected[4] && Messy->GetBag()[3].IsEmpty());
	State->MoveItem(EMageStorage::Stash, 39, EMageStorage::Stash, 70);
	Station = *TActorIterator<AMageStashStation>(Test.World);
	Station->SetActorLocation(FVector(5000.0f, 0.0f, 0.0f));
	Player->ServerSortItems_Implementation(EMageStorage::Stash);
	TestTrue(TEXT("Not from far away"), State->GetStash()[70] == BetterRing);
	Station->SetActorLocation(FVector(200.0f, 0.0f, 0.0f));
	Player->ServerSortItems_Implementation(EMageStorage::Stash);
	TestTrue(TEXT("Next to it"), State->GetStash()[0] == BetterRing);
	State->MoveItem(EMageStorage::Stash, 0, EMageStorage::Stash, 39);

	// Everything at once
	auto Count = [](const TArray<FMageItem>& Items) { int32 Used = 0; for (const FMageItem& Item : Items) { Used += Item.IsEmpty() ? 0 : 1; } return Used; };
	const TArray<FMageItem> BagBefore = State->GetBag();
	const TArray<FMageItem> StashBefore = State->GetStash();
	const TArray<FMageItem> WornBefore = State->GetEquipment();
	const int32 InBag = Count(BagBefore);
	const int32 InStash = Count(StashBefore);
	Station->SetActorLocation(FVector(5000.0f, 0.0f, 0.0f));
	Player->ServerMoveAllItems_Implementation(true);
	TestTrue(TEXT("Not everything from far away"), InBag > 0 && State->GetBag() == BagBefore);
	Station->SetActorLocation(FVector(200.0f, 0.0f, 0.0f));
	Player->ServerMoveAllItems_Implementation(true);
	TestTrue(TEXT("Everything stored"), Count(State->GetBag()) == 0 && Count(State->GetStash()) == InBag + InStash);
	Player->ServerMoveAllItems_Implementation(false);
	TestTrue(TEXT("Everything taken"), Count(State->GetBag()) == InBag + InStash && Count(State->GetStash()) == 0);
	TestTrue(TEXT("What is worn stays"), State->GetEquipment() == WornBefore);

	TArray<FMageItem> Many;
	Many.Init(Ring, MageItems::StashSize);
	AMagePlayerState* Crowded = Test.World->SpawnActor<AMagePlayerState>();
	Crowded->Restore(1, 0, EMageClass::Fire, { Hat }, {}, {}, {}, {}, EMagePetKind::LittleSlime, Many);
	TestFalse(TEXT("Not all fit in the bag"), Crowded->MoveAllItems(EMageStorage::Stash, EMageStorage::Bag));
	TestTrue(TEXT("The rest stays"), Crowded->GetBag()[0] == Hat && Count(Crowded->GetBag()) == MageItems::BagSize
		&& Count(Crowded->GetStash()) == MageItems::StashSize - MageItems::BagSize + 1);

	State->MoveItem(EMageStorage::Bag, State->GetBag().Find(BetterRing), EMageStorage::Stash, 39);

	// Full: nothing is lost
	while (State->HasSpace())
	{
		State->AddItem(Ring);
	}
	TestFalse(TEXT("No space"), State->MoveItem(EMageStorage::Stash, 39, EMageStorage::Bag));
	TestTrue(TEXT("It stays"), State->GetStash()[39] == BetterRing);
	TestTrue(TEXT("But it can change places"), State->MoveItem(EMageStorage::Stash, 39, EMageStorage::Bag, 0) && State->GetStash()[39] == Hat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageInteractTest, "Mage.Interact", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageInteractTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageCharacter* Mage = Test.SpawnWalking<AMageCharacter>(0.0f, 0.0f);
	const FVector Start = Mage->GetActorLocation();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = Test.World->SpawnActor<AMagePlayerState>();
	Player->Possess(Mage);
	Player->ClientSetHUD_Implementation(AMageHUD::StaticClass());
	AMageHUD* HUD = Player->GetHUD<AMageHUD>();
	if (!TestNotNull(TEXT("Has a HUD"), HUD))
	{
		return false;
	}

	const FVector Near(200.0f, 0.0f, 0.0f);
	AMageStation* Stations[] = {
		Test.World->SpawnActor<AMageCraftingStation>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageStashStation>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageCookingStation>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageSmelter>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageWoodshop>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageLoom>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageTannery>(Near, FRotator::ZeroRotator),
		Test.World->SpawnActor<AMageShop>(Near, FRotator::ZeroRotator) };
	const EMagePanel Panels[] = { EMagePanel::Upgrade, EMagePanel::Stash, EMagePanel::Cooking,
		EMagePanel::Smelting, EMagePanel::Woodworking, EMagePanel::Weaving, EMagePanel::Leatherworking, EMagePanel::Shop };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Stations); ++Index)
	{
		const FString Name = Stations[Index]->GetLabel();
		Player->Interact(Stations[Index]);
		TestTrue(Name + TEXT(": opens"), HUD->GetPanel() == Panels[Index]);
		Player->Interact(Stations[Index]);
		TestTrue(Name + TEXT(": a double click leaves it open"), HUD->GetPanel() == Panels[Index]);
		TestTrue(Name + TEXT(": closes"), HUD->ClosePanel() && HUD->GetPanel() == EMagePanel::None);
	}
	TestFalse(TEXT("Nothing left to close"), HUD->ClosePanel());

	// The other tab of the crafting station
	Player->Interact(Stations[0]);
	HUD->TogglePanel(EMagePanel::Fusion);
	Player->Interact(Stations[0]);
	TestTrue(TEXT("A click does not leave the tab"), HUD->GetPanel() == EMagePanel::Fusion);
	TestTrue(TEXT("It also closes"), HUD->ClosePanel() && HUD->GetPanel() == EMagePanel::None);

	// From far away it walks there, around whatever is in the way
	AMageStation* Stash = Stations[1];
	Stash->SetActorLocation(FVector(1500.0f, 0.0f, 0.0f));
	Test.AddBlock(FVector(700.0f, 0.0f, 0.0f), FVector(200.0f, 500.0f, 400.0f));
	Player->Interact(Stash);
	TestTrue(TEXT("Not from far away"), HUD->GetPanel() == EMagePanel::None);
	Test.Advance(6.0f);
	TestTrue(TEXT("Walks to the stash"), Stash->IsInReach(Mage));
	TestTrue(TEXT("Opens it on arrival"), HUD->GetPanel() == EMagePanel::Stash);
	HUD->ClosePanel();

	const auto Return = [&] { Mage->GetCharacterMovement()->StopMovementImmediately(); Mage->SetActorLocation(Start); };
	Return();
	Player->Interact(Stash);
	Test.Advance(0.3f);
	TestTrue(TEXT("On its way"), Mage->GetActorLocation().X > 30.0);
	Mage->AddMovementInput(FVector::BackwardVector);
	Test.Advance(6.0f);
	TestTrue(TEXT("Moving by hand cancels it"), !Stash->IsInReach(Mage) && HUD->GetPanel() == EMagePanel::None);

	// The altar opens its window like the stations
	Return();
	AMageAltar* Altar = Test.World->SpawnActor<AMageAltar>(FVector(-1500.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->Interact(Altar);
	Test.Advance(5.0f);
	TestTrue(TEXT("Walks to the altar and opens it"), Altar->IsInReach(Mage) && HUD->GetPanel() == EMagePanel::Altar);
	Player->Interact(Altar);
	TestTrue(TEXT("Another click does not close it"), HUD->GetPanel() == EMagePanel::Altar);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageGatheringTest, "Mage.Gathering", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageGatheringTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.AddFloor();
	AMageCharacter* Mages[2];
	AMagePlayerState* States[2];
	AMagePlayerController* Players[2];
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Mages[Index] = Test.SpawnWalking<AMageCharacter>(0.0f, 200.0f * Index);
		States[Index] = Test.World->SpawnActor<AMagePlayerState>();
		Players[Index] = Test.World->SpawnActor<AMagePlayerController>();
		Players[Index]->SetAsLocalPlayerController();
		Players[Index]->PlayerState = States[Index];
		Players[Index]->Possess(Mages[Index]);
	}
	const auto Has = [&](int32 Index, EMageResource Resource, int32 Tier = 1) { return States[Index]->CountResource(Resource, Tier); };

	// Each kind gives its own resource and teaches its own skill
	const TSubclassOf<AMageResourceNode> Kinds[] = { AMageOreVein::StaticClass(), AMageTree::StaticClass(), AMageFiberPlant::StaticClass(), AMageCarcass::StaticClass() };
	const EMageTrade Trades[] = { EMageTrade::Mining, EMageTrade::Logging, EMageTrade::Harvesting, EMageTrade::Skinning };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AMageResourceNode* Node = Test.World->SpawnActor<AMageResourceNode>(Kinds[Index], FVector(180.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
		Players[0]->ServerGather_Implementation(Node);
		Test.Advance(2.5f);
		TestEqual(Node->GetLabel() + TEXT(": not yet"), Has(0, static_cast<EMageResource>(Index)), 0);
		Test.Advance(1.0f);
		TestEqual(Node->GetLabel() + TEXT(": two"), Has(0, static_cast<EMageResource>(Index)), 2);
		TestEqual(Node->GetLabel() + TEXT(": teaches"), States[0]->GetTrade(Trades[Index]).Experience, MageResources::GatheringExperience);
		Node->Destroy();
	}

	// Empty only for whoever used it, and for a while
	AMageOreVein* Vein = Test.World->SpawnActor<AMageOreVein>(FVector(180.0f, 100.0f, 0.0f), FRotator::ZeroRotator);
	Players[0]->ServerGather_Implementation(Vein);
	Test.Advance(3.2f);
	TestTrue(TEXT("Empty for one"), Has(0, EMageResource::Ore) == 4 && !Vein->IsReadyFor(Mages[0]));
	TestTrue(TEXT("Full for the other"), Vein->IsReadyFor(Mages[1]));
	Players[0]->ServerGather_Implementation(Vein);
	TestNull(TEXT("Nothing to gather"), Mages[0]->GetGathering());
	Players[1]->ServerGather_Implementation(Vein);
	Test.Advance(3.2f);
	TestEqual(TEXT("Also for the other"), Has(1, EMageResource::Ore), 2);
	Test.Advance(58.0f);
	TestTrue(TEXT("Full again"), Vein->IsReadyFor(Mages[0]));

	// What interrupts it
	const FVector Place = Mages[0]->GetActorLocation();
	Players[0]->ServerGather_Implementation(Vein);
	Test.Advance(1.0f);
	TestTrue(TEXT("Half way"), Mages[0]->GetGatheringProgress() > 0.25f && Mages[0]->GetGatheringProgress() < 0.45f);
	Players[0]->ServerGather_Implementation(Vein);
	TestTrue(TEXT("Another click does not start over"), Mages[0]->GetGatheringProgress() > 0.25f);
	Mages[0]->SetActorLocation(Place + FVector(0.0f, 90.0f, 0.0f));
	Test.Advance(3.0f);
	TestEqual(TEXT("Moving"), Has(0, EMageResource::Ore), 4);
	Mages[0]->SetActorLocation(Place);
	Players[0]->ServerGather_Implementation(Vein);
	Test.Advance(1.0f);
	TestTrue(TEXT("It can cast"), Mages[0]->ActivateSlot(EMageAbilitySlot::Basic));
	TestNull(TEXT("Casting"), Mages[0]->GetGathering());
	Mages[0]->SetActorLocation(Place + FVector(-1000.0f, 0.0f, 0.0f));
	Players[0]->ServerGather_Implementation(Vein);
	TestNull(TEXT("Not from far away"), Mages[0]->GetGathering());

	// By clicking it walks there, although it is solid, and starts on arrival
	Players[0]->ClientSetHUD_Implementation(AMageHUD::StaticClass());
	Players[0]->Interact(Vein);
	Test.Advance(7.0f);
	TestEqual(TEXT("Walks and gathers"), Has(0, EMageResource::Ore), 6);

	// A full bag loses nothing
	FMageItem Hat;
	Hat.Slot = EMageItemSlot::Hat;
	Hat.Level = 1;
	while (States[1]->HasSpace()) { States[1]->AddItem(Hat); }
	AMageTree* Tree = Test.World->SpawnActor<AMageTree>(Mages[1]->GetActorLocation() * FVector(1.0, 1.0, 0.0) + FVector(0.0f, 180.0f, 0.0f), FRotator::ZeroRotator);
	Players[1]->ServerGather_Implementation(Tree);
	TestTrue(TEXT("No room"), !Mages[1]->GetGathering() && Tree->IsReadyFor(Mages[1]));

	// Levels help
	TestTrue(TEXT("Faster"), FMath::IsNearlyEqual(MageResources::GetGatheringTime(11), 2.0f, 0.001f) && MageResources::GetGatheringTime(FMageTradeProgress::MaxLevel) > 1.0f);
	States[0]->AddTradeExperience(EMageTrade::Mining, 1000000);
	AMageOreVein* Deep = Test.World->SpawnActor<AMageOreVein>(Mages[0]->GetActorLocation() * FVector(1.0, 1.0, 0.0), FRotator::ZeroRotator);
	Deep->Tier = 2;
	TestTrue(TEXT("One more, of its tier"), Deep->Gather(Mages[0], 0.94f) && Has(0, EMageResource::Ore, 2) == 3);
	TestFalse(TEXT("Once"), Deep->Gather(Mages[0], 0.0f));

	// Animals leave a carcass of the tier of their zone
	AMagePig* Pig = Test.SpawnWalking<AMagePig>(2000.0f, 0.0f);
	Pig->Tier = 3;
	MageCombat::ApplyDamage(nullptr, Pig, 1000.0f);
	TestEqual(TEXT("One carcass"), Test.Count<AMageCarcass>(), 1);
	AMageCarcass* Carcass = *TActorIterator<AMageCarcass>(Test.World);
	TestTrue(FString::Printf(TEXT("Where it died (tier %d, height %.1f)"), Carcass->Tier, Carcass->GetActorLocation().Z), Carcass->Tier == 3 && FMath::Abs(Carcass->GetActorLocation().Z) < 15.0);
	const FBox Lying = Carcass->GetComponentsBoundingBox(true);
	TestTrue(TEXT("It is the pig, resting on the ground"), Carcass->GetLabel() == TEXT("Dead Pig") && Lying.GetSize().X > 100.0 && FMath::Abs(Lying.Min.Z) < 15.0);
	const int32 HidesBefore = Has(0, EMageResource::Hide, 3);
	Mages[0]->SetActorLocation(Carcass->GetActorLocation() + FVector(-150.0f, 0.0f, 100.0f));
	Test.Advance(0.5f);
	TestEqual(TEXT("Killing it gives no hides"), HidesBefore, 0);
	Players[0]->Interact(Carcass);
	Test.Advance(4.0f);
	TestTrue(TEXT("Skinning it does"), Has(0, EMageResource::Hide, 3) >= 2 && !Carcass->IsReadyFor(Mages[0]) && Carcass->IsReadyFor(Mages[1]));

	// In their zone, on the floor, apart from each other and not where the king lives
	FTestWorld Hunt;
	Hunt.AddFloor();
	AMageHuntingZone* Zone = Hunt.World->SpawnActor<AMageHuntingZone>(FVector::ZeroVector, FRotator::ZeroRotator);
	Zone->Tier = 2;
	Hunt.Advance(8.0f);
	TestEqual(TEXT("All of them, with nobody inside"), Hunt.Count<AMageResourceNode>(), 15);
	TestEqual(TEXT("Five of each"), Hunt.Count<AMageTree>(), 5);
	for (const AMageResourceNode* Node : TActorRange<AMageResourceNode>(Hunt.World))
	{
		TestTrue(TEXT("In a good place"), Zone->Contains(Node->GetActorLocation()) && FMath::Abs(Node->GetActorLocation().Z) < 1.0
			&& FVector::Dist2D(Node->GetActorLocation(), Zone->BossOffset) >= 600.0 && Node->Tier == 2);
		for (const AMageResourceNode* Other : TActorRange<AMageResourceNode>(Hunt.World))
		{
			TestTrue(TEXT("Apart"), Node == Other || FVector::Dist2D(Node->GetActorLocation(), Other->GetActorLocation()) >= 400.0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageResourcesTest, "Mage.Resources", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageResourcesTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Possess(Mage);
	const auto Stack = [](EMageResource Resource, int32 Amount, int32 Tier = 1) { return FMageItem::MakeStack(Resource, Tier, Amount); };
	const auto Used = [State] { int32 Total = 0; for (const FMageItem& Item : State->GetBag()) { Total += !Item.IsEmpty(); } return Total; };
	const auto Piece = [](EMageItemSlot Slot, int32 Level = 1, int32 Tier = 1) { FMageItem Item; Item.Slot = Slot; Item.Level = Level; Item.Tier = Tier; return Item; };

	// Stacks of 50
	State->AddItem(Stack(EMageResource::Ore, 30));
	State->AddItem(Stack(EMageResource::Ore, 30));
	TestTrue(TEXT("Fills one before using another"), State->GetBag()[0].Amount == 50 && State->GetBag()[1].Amount == 10 && Used() == 2);
	State->AddItem(Stack(EMageResource::Ore, 5, 2));
	TestTrue(TEXT("Tiers are not mixed"), Used() == 3 && State->CountResource(EMageResource::Ore, 1) == 60 && State->CountResource(EMageResource::Ore, 2) == 5);
	TestFalse(TEXT("Cannot be worn"), State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Equipment));
	for (int32 Slot = 0; Slot < MageItems::SlotCount; ++Slot)
	{
		TestFalse(TEXT("Nor by force"), State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Equipment, Slot));
	}
	TestEqual(TEXT("Worth nothing"), MageItems::GetPower(State->GetBag()[0]), 0);

	// Moving them
	State->MoveItem(EMageStorage::Bag, 1, EMageStorage::Bag, 9);
	State->AddItem(Stack(EMageResource::Ore, 45));
	TestTrue(TEXT("The one that is not full, wherever it is"), State->GetBag()[9].Amount == 50 && State->GetBag()[1].Amount == 5);
	State->MoveItem(EMageStorage::Bag, 9, EMageStorage::Stash, 3);
	State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Bag, 1);
	TestTrue(TEXT("Dropping one on another fills it"), State->GetBag()[1].Amount == 50 && State->GetBag()[0].Amount == 5);
	State->MoveItem(EMageStorage::Bag, 0, EMageStorage::Bag, 2);
	TestTrue(TEXT("Different ones change places"), State->GetBag()[0].Tier == 2 && State->GetBag()[2].Tier == 1);
	State->AddItem(Piece(EMageItemSlot::Boots));
	State->AddItem(Stack(EMageResource::Wood, 7));
	State->MoveItem(EMageStorage::Stash, 3, EMageStorage::Bag, 20);
	State->MoveItem(EMageStorage::Bag, 20, EMageStorage::Bag, 40);
	State->SortItems(EMageStorage::Bag);
	TestTrue(TEXT("Sorted: pieces, then resources"), State->GetBag()[0].IsPiece() && State->GetBag()[1] == Stack(EMageResource::Ore, 5, 2)
		&& State->GetBag()[2].Amount == 50 && State->GetBag()[3].Amount == 50 && State->GetBag()[4].Amount == 5 && State->GetBag()[5] == Stack(EMageResource::Wood, 7) && Used() == 6);
	TestTrue(TEXT("All to the stash"), State->MoveAllItems(EMageStorage::Bag, EMageStorage::Stash) && Used() == 0);
	TestTrue(TEXT("And back"), State->MoveAllItems(EMageStorage::Stash, EMageStorage::Bag) && State->CountResource(EMageResource::Ore, 1) == 105);

	// Saved and restored, whatever the file says
	AMagePlayerState* Saved = Test.World->SpawnActor<AMagePlayerState>();
	Saved->Restore(1, 0, EMageClass::Fire, { Stack(EMageResource::Ore, 20, 3), Stack(EMageResource::Ore, 9999), Stack(static_cast<EMageResource>(99), 5), Stack(EMageResource::Ore, 5, 0), Stack(EMageResource::Ore, -5) },
		{ Stack(EMageResource::Ore, 5) }, { FMageTradeProgress() });
	TestTrue(TEXT("Kept"), Saved->GetBag()[0] == Stack(EMageResource::Ore, 20, 3));
	TestTrue(TEXT("Corrected"), Saved->GetBag()[1].Amount == 50 && Saved->GetBag()[2].IsEmpty() && Saved->GetBag()[3].IsEmpty() && Saved->GetBag()[4].IsEmpty());
	TestTrue(TEXT("Not worn"), Saved->GetEquipment()[0].IsEmpty());
	TestEqual(TEXT("An old file has fewer skills"), Saved->GetTrade(EMageTrade::Leatherworking).Level, 1);

	// Refining, each one at its station
	const EMageTrade Skills[] = { EMageTrade::Smelting, EMageTrade::Woodworking, EMageTrade::Weaving, EMageTrade::Leatherworking };
	UClass* Stations[] = { AMageSmelter::StaticClass(), AMageWoodshop::StaticClass(), AMageLoom::StaticClass(), AMageTannery::StaticClass() };
	for (int32 Index = 0; Index < 4; ++Index)
	{
		AMagePlayerState* Worker = Test.World->SpawnActor<AMagePlayerState>();
		Player->PlayerState = Worker;
		Mage->SetPlayerState(Worker);
		const EMageResource Raw = static_cast<EMageResource>(Index);
		const EMageResource Refined = static_cast<EMageResource>(Index + 4);
		Worker->AddItem(Stack(Raw, 41));
		const auto Station = [&](int32 Which) { return Test.World->SpawnActor<AMageStation>(Stations[Which], FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator); };
		AMageStation* Wrong = Station((Index + 1) % 4);
		Player->ServerRefine_Implementation(Skills[Index], 1, true);
		TestEqual(TEXT("Not at another station"), Worker->CountResource(Raw, 1), 41);
		Wrong->Destroy();
		AMageStation* Right = Station(Index);
		Player->ServerRefine_Implementation(Skills[Index], 1, false);
		TestEqual(TEXT("Once"), Worker->CountResource(Raw, 1), 39);
		Player->ServerRefine_Implementation(Skills[Index], 1, true);
		TestEqual(TEXT("Until there are not enough"), Worker->CountResource(Raw, 1), 1);
		// 20 tries at 60 % or more
		TestTrue(FString::Printf(TEXT("Some work (%d of 20)"), Worker->CountResource(Refined, 1)), Worker->CountResource(Refined, 1) >= 3 && Worker->CountResource(Refined, 1) <= 20);
		TestTrue(TEXT("Every try teaches"), Worker->GetTrade(Skills[Index]).Level == 3 && Worker->GetTrade(Skills[Index]).Experience == 50);
		Player->ServerRefine_Implementation(EMageTrade::Mining, 1, true);
		Right->Destroy();
	}
	Player->PlayerState = State;
	Mage->SetPlayerState(State);

	TOptional<bool> Worked = State->Refine(EMageTrade::Smelting, 1, 0.61f);
	TestTrue(TEXT("Fails above 60 %"), Worked.IsSet() && !*Worked);
	TestTrue(TEXT("The ore is lost"), State->CountResource(EMageResource::Ore, 1) == 103 && State->CountResource(EMageResource::Ingot, 1) == 0);
	TestEqual(TEXT("But it teaches"), State->GetTrade(EMageTrade::Smelting).Experience, MageResources::RefiningExperience);
	Worked = State->Refine(EMageTrade::Smelting, 2, 0.59f);
	TestTrue(TEXT("Keeps the tier"), Worked.IsSet() && *Worked && State->CountResource(EMageResource::Ingot, 2) == 1 && State->CountResource(EMageResource::Ingot, 1) == 0);
	TestFalse(TEXT("Not what is not refined"), State->Refine(EMageTrade::Mining, 1, 0.0f).IsSet() || State->Refine(EMageTrade::Cooking, 1, 0.0f).IsSet());
	TestTrue(TEXT("Levels help"), MageResources::GetRefiningChance(11) > 0.79f && MageResources::GetRefiningChance(FMageTradeProgress::MaxLevel) <= 1.0f);

	// With the bag full: only if what is spent leaves room
	AMagePlayerState* Full = Test.World->SpawnActor<AMagePlayerState>();
	Full->AddItem(Stack(EMageResource::Fiber, 4));
	while (Full->HasSpace()) { Full->AddItem(Piece(EMageItemSlot::Hat)); }
	TestFalse(TEXT("No room for the cloth"), Full->Refine(EMageTrade::Weaving, 1, 0.0f).IsSet());
	TestEqual(TEXT("Nothing is spent"), Full->CountResource(EMageResource::Fiber, 1), 4);
	Full->DestroyItem(0);
	Full->AddItem(Stack(EMageResource::Fiber, 2));
	TestTrue(TEXT("The last ones leave their space"), Full->Refine(EMageTrade::Weaving, 1, 0.0f).IsSet() && Full->GetBag()[0] == Stack(EMageResource::Cloth, 1));

	// Leveling up: each kind with its resource, of its tier
	const EMageResource Expected[] = { EMageResource::Planks, EMageResource::Planks, EMageResource::Cloth, EMageResource::Cloth, EMageResource::Leather, EMageResource::Leather,
		EMageResource::Ingot, EMageResource::Ingot, EMageResource::Ingot };
	for (int32 Slot = 0; Slot < MageItems::SlotCount; ++Slot)
	{
		TestTrue(MageItems::GetSlotName(static_cast<EMageItemSlot>(Slot)), MageItems::GetMaterial(static_cast<EMageItemSlot>(Slot)) == Expected[Slot]);
	}
	const int32 RingSlot = static_cast<int32>(EMageItemSlot::LifeRing);
	State->AddItem(Piece(EMageItemSlot::LifeRing));
	State->MoveItem(EMageStorage::Bag, State->GetBag().IndexOfByKey(Piece(EMageItemSlot::LifeRing)), EMageStorage::Equipment);
	State->AddItem(Stack(EMageResource::Planks, 50));
	TestFalse(TEXT("Not with other resources, nor of another tier"), State->LevelUpItem(RingSlot, true));
	State->AddItem(Stack(EMageResource::Ingot, 46));
	Player->ServerLevelUp_Implementation(RingSlot, true, Piece(EMageItemSlot::LifeRing));
	TestEqual(TEXT("Only next to a station"), State->GetEquipment()[RingSlot].Level, 1);
	Test.World->SpawnActor<AMageCraftingStation>(FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Player->ServerLevelUp_Implementation(RingSlot, true, Piece(EMageItemSlot::LifeRing, 4));
	TestEqual(TEXT("Only the piece that was seen"), State->GetEquipment()[RingSlot].Level, 1);
	Player->ServerLevelUp_Implementation(RingSlot, true, Piece(EMageItemSlot::LifeRing));
	TestTrue(TEXT("Level 2 for 1 ingot"), State->GetEquipment()[RingSlot].Level == 2 && State->CountResource(EMageResource::Ingot, 1) == 45);
	TestEqual(TEXT("It counts"), Mage->GetAttributes()->GetMaxHealth(), 105.5f);
	while (State->LevelUpItem(RingSlot, true)) {}
	TestTrue(TEXT("45 in total up to level 10"), State->GetEquipment()[RingSlot].Level == 10 && State->CountResource(EMageResource::Ingot, 1) == 1);
	State->AddItem(Stack(EMageResource::Ingot, 50));
	TestFalse(TEXT("And no more"), State->LevelUpItem(RingSlot, true));
	TestTrue(TEXT("The next tier starts above"), MageItems::GetValue(Piece(EMageItemSlot::Staff, 1, 2)) > MageItems::GetValue(Piece(EMageItemSlot::Staff, 10, 1)));
	TestFalse(TEXT("Indices out of range"), State->LevelUpItem(-1, false) || State->LevelUpItem(999, true));

	// Another tier is not a material for fusing, and neither is a resource
	AMagePlayerState* Smith = Test.World->SpawnActor<AMagePlayerState>();
	Smith->AddItem(Piece(EMageItemSlot::Staff));
	Smith->AddItem(Piece(EMageItemSlot::Staff, 1, 2));
	Smith->AddItem(Stack(EMageResource::Ore, 1));
	Smith->AddItem(Piece(EMageItemSlot::Staff, 7));
	TestTrue(TEXT("Only of the same tier"), !Smith->IsFusionMaterial(0, false, 1) && !Smith->IsFusionMaterial(0, false, 2) && Smith->IsFusionMaterial(0, false, 3) && !Smith->IsFusionMaterial(2, false, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageAltarTest, "Mage.Altar", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageAltarTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	Test.World->SpawnActor<AMageAltar>(FVector(1000.0f, 0.0f, -100.0f), FRotator::ZeroRotator);
	const FVector Near(800.0f, 0.0f, 0.0f);
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(Near);
	AMagePlayerState* State = Test.World->SpawnActor<AMagePlayerState>();
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetAsLocalPlayerController();
	Player->PlayerState = State;
	Player->Build = EMageClass::Water;
	Player->Possess(Mage);
	const FMageBuild Water = EMageClass::Water;

	Mage->ServerAddElement(EMageClass::Wind, EMageClass::Count);
	TestTrue(TEXT("Not at level 1"), Mage->GetBuild() == Water);
	State->AddExperience(50 + 100 + 150 + 200, 10);
	TestEqual(TEXT("Level 5"), State->GetMageLevel(), 5);
	Mage->SetActorLocation(FVector::ZeroVector);
	Mage->ServerAddElement(EMageClass::Wind, EMageClass::Count);
	TestTrue(TEXT("Not from far away"), Mage->GetBuild() == Water);

	Mage->SetActorLocation(Near);
	Mage->ServerAddElement(EMageClass::Water, EMageClass::Count);
	Mage->ServerAddElement(EMageClass::Ice, EMageClass::Count);
	TestTrue(TEXT("Only another basic element"), Mage->GetBuild() == Water);
	Mage->ServerChooseAbility(EMageAbilitySlot::Basic, EMageClass::Wind);
	TestTrue(TEXT("Only abilities of its elements"), Mage->GetBuild() == Water);

	Mage->ServerAddElement(EMageClass::Wind, EMageClass::Count);
	TestEqual(TEXT("Second element"), Mage->GetBuild().Elements.Num(), 2);
	TestTrue(TEXT("The abilities stay"), Mage->GetBuild().Sources == Water.Sources);
	TestTrue(TEXT("Forms ice"), Mage->GetBuild().HasSource(EMageClass::Ice) && !Mage->GetBuild().GetSecondPair() && !Mage->GetBuild().GetTriple());

	Mage->ServerChooseAbility(EMageAbilitySlot::Basic, EMageClass::Ice);
	Mage->ServerChooseAbility(EMageAbilitySlot::Strong, EMageClass::Wind);
	Mage->ActivateSlot(EMageAbilitySlot::Basic);
	Mage->ActivateSlot(EMageAbilitySlot::Strong);
	TestEqual(TEXT("Casts ice"), Test.Count<AMageIceLance>(), 1);
	TestFalse(TEXT("Each button has its own"), Mage->GetBuild().GetSource(EMageAbilitySlot::Area) != EMageClass::Water);
	Mage->ServerChooseAbility(EMageAbilitySlot::Strong, EMageClass::Water);
	TestFalse(TEXT("Changing it does not reset the cooldown"), Mage->ActivateSlot(EMageAbilitySlot::Strong));
	Mage->SetActorLocation(FVector::ZeroVector);
	Mage->ServerChooseAbility(EMageAbilitySlot::Area, EMageClass::Ice);
	TestTrue(TEXT("Only next to the altar"), Mage->GetBuild().GetSource(EMageAbilitySlot::Area) == EMageClass::Water);

	Mage->SetActorLocation(Near);
	Mage->ServerAddElement(EMageClass::Earth, EMageClass::Wind);
	TestEqual(TEXT("The third one needs level 10"), Mage->GetBuild().Elements.Num(), 2);
	State->AddExperience(100000, 10);
	Mage->ServerAddElement(EMageClass::Earth, EMageClass::Count);
	Mage->ServerAddElement(EMageClass::Earth, EMageClass::Fire);
	TestEqual(TEXT("And one of its elements to join"), Mage->GetBuild().Elements.Num(), 2);
	Mage->ServerAddElement(EMageClass::Earth, EMageClass::Wind);
	const FMageBuild Full = Mage->GetBuild();
	TestTrue(TEXT("Ice and sand are crystal"), Full.GetFirstPair() && Full.GetFirstPair()->Name == TEXT("Ice") && Full.GetSecondPair() && Full.GetSecondPair()->Name == TEXT("Sand")
		&& Full.GetTriple() && Full.GetTriple()->Name == TEXT("Crystal"));
	Mage->ServerAddElement(EMageClass::Fire, EMageClass::Wind);
	TestTrue(TEXT("No more than three"), Mage->GetBuild() == Full);
	TestTrue(TEXT("Remembered for the next body and to be saved"), Player->Build == Full && State->GetBuild() == Full);

	// Another element can take the place of any of them
	Mage->ServerChooseAbility(EMageAbilitySlot::Area, EMageClass::Sand);
	Mage->ServerChooseAbility(EMageAbilitySlot::Ultimate, EMageClass::Earth);
	Mage->ServerChangeElement(EMageClass::Water, EMageClass::Wind);
	Mage->ServerChangeElement(EMageClass::Fire, EMageClass::Water);
	TestTrue(TEXT("Only for one that it does not have"), Mage->GetBuild().Elements == Full.Elements);
	Mage->SetActorLocation(FVector::ZeroVector);
	Mage->ServerChangeElement(EMageClass::Water, EMageClass::Fire);
	TestTrue(TEXT("Not from far away"), Mage->GetBuild().Elements == Full.Elements);
	Mage->SetActorLocation(Near);
	const int32 Price = 20 * State->GetMageLevel();
	State->AddGold(Price - 1);
	Mage->ServerChangeElement(EMageClass::Water, EMageClass::Fire);
	TestTrue(TEXT("Not without enough gold"), Mage->GetBuild().Elements == Full.Elements && State->GetGold() == Price - 1);
	State->AddGold(Price + 1);
	Mage->ServerChangeElement(EMageClass::Water, EMageClass::Wind);
	TestEqual(TEXT("What is not possible is not charged"), State->GetGold(), Price * 2);
	Mage->ServerChangeElement(EMageClass::Water, EMageClass::Fire);
	TestEqual(TEXT("Costs gold"), State->GetGold(), Price);
	const FMageBuild Changed = Mage->GetBuild();
	TestTrue(TEXT("Takes its place"), Changed.Elements == TArray<EMageClass>({ EMageClass::Fire, EMageClass::Wind, EMageClass::Earth }) && Changed.Joined == EMageClass::Wind);
	TestTrue(TEXT("What was lost is replaced, and the rest stays"), Changed.Sources == TArray<EMageClass>({ EMageClass::Fire, EMageClass::Fire, EMageClass::Sand, EMageClass::Earth }));
	Mage->ServerChangeElement(EMageClass::Wind, EMageClass::Water);
	TestTrue(TEXT("The third one joins the new one"), Mage->GetBuild().Joined == EMageClass::Water && Mage->GetBuild().GetTriple() && Mage->GetBuild().GetTriple()->Name == TEXT("Swamp"));
	FMageBuild Pair = EMageClass::Ice;
	Pair.Change(EMageClass::Water, EMageClass::Earth);
	FMageBuild Crystal = EMageClass::Crystal;
	TestTrue(TEXT("Crystal comes from ice and sand"), Crystal.Elements == Full.Elements && Crystal.Joined == Full.Joined && Crystal.HasSource(EMageClass::Crystal));
	Crystal.Change(EMageClass::Water, EMageClass::Fire);
	TestTrue(TEXT("And is lost with any of them"), Crystal.Sources == FMageBuild(EMageClass::Fire).Sources);
	TestTrue(TEXT("From one pair to another"), Pair.Sources == FMageBuild(EMageClass::Sand).Sources && Pair.GetFirstPair()->Result == EMageClass::Sand);

	// Every way to choose the elements leads somewhere, and the same pairs always to the same place
	TSet<FString> Triples;
	int32 Ways = 0;
	for (int32 Way = 0; Way < 4 * 4 * 4 * 2; ++Way)
	{
		FMageBuild Build = static_cast<EMageClass>(Way % 4);
		const EMageClass First = Build.Elements[0];
		const EMageClass Second = static_cast<EMageClass>(Way / 4 % 4);
		Build.Add(Second, EMageClass::Count);
		Build.Add(static_cast<EMageClass>(Way / 16 % 4), Way / 64 == 0 ? First : Second);
		if (Build.Elements.Num() == 3)
		{
			++Ways;
			if (TestTrue(TEXT("Has a triple"), Build.GetFirstPair() && Build.GetSecondPair() && Build.GetTriple()))
			{
				Triples.Add(Build.GetTriple()->Name);
			}
		}
	}
	TestEqual(TEXT("Ways to choose"), Ways, 48);
	TestEqual(TEXT("Different triples"), Triples.Num(), 12);

	// What comes from the file of the player
	FMageBuild Saved = Full;
	Saved.Validate();
	TestTrue(TEXT("What is right stays"), Saved == Full);
	Saved.Elements = { EMageClass::Water, EMageClass::Water, EMageClass::Ice, EMageClass::Wind, static_cast<EMageClass>(200) };
	Saved.Sources = { EMageClass::Ice, EMageClass::Fire, static_cast<EMageClass>(200) };
	Saved.Validate();
	TestTrue(TEXT("Wrong elements out"), Saved.Elements == TArray<EMageClass>({ EMageClass::Water, EMageClass::Wind }) && Saved.Joined == EMageClass::Count);
	TestTrue(TEXT("Wrong abilities out"), Saved.Sources == TArray<EMageClass>({ EMageClass::Ice, EMageClass::Water, EMageClass::Water, EMageClass::Water }));
	Saved.Elements.Reset();
	Saved.Sources.Reset();
	Saved.Validate();
	TestTrue(TEXT("Never without elements"), Saved == FMageBuild());
	TestTrue(TEXT("The ice mages of before keep both elements"), FMageBuild(EMageClass::Ice).Elements == TArray<EMageClass>({ EMageClass::Water, EMageClass::Wind }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMageInputTest, "Mage.Input", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FMageInputTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AMageCharacter* Mage = Test.Spawn<AMageCharacter>(FVector::ZeroVector);

	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	Test.World->SetGameInstance(Game);
	ULocalPlayer* LocalPlayer = NewObject<ULocalPlayer>(GEngine);
	Game->AddLocalPlayer(LocalPlayer, FPlatformUserId::CreateFromInternalId(0));
	AMagePlayerController* Player = Test.World->SpawnActor<AMagePlayerController>();
	Player->SetPlayer(LocalPlayer);
	Player->Possess(Mage);

	// The engine applies new mappings outside of the world tick, so it has to be forced here
	FModifyContextOptions Now;
	Now.bForceImmediately = true;
	ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer)->RequestRebuildControlMappings(Now);
	Test.Advance(0.1f);

	auto Hold = [&](const FKey& Key)
	{
		Mage->GetCharacterMovement()->StopMovementImmediately();
		const FVector Start = Mage->GetActorLocation();
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.0f));
		Test.Advance(0.2f);
		Player->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.0f));
		const FVector Moved = Mage->GetActorLocation() - Start;
		Test.Advance(0.1f);
		return Moved.GetSafeNormal();
	};

	TestEqual(TEXT("W goes up"), Hold(EKeys::W), FVector::ForwardVector);
	TestEqual(TEXT("S goes down"), Hold(EKeys::S), FVector::BackwardVector);
	TestEqual(TEXT("D goes right"), Hold(EKeys::D), FVector::RightVector);
	TestEqual(TEXT("A goes left"), Hold(EKeys::A), FVector::LeftVector);

	Hold(EKeys::LeftMouseButton);
	TestEqual(TEXT("Left click casts the fireball"), Test.Count<AMageProjectile>(), 1);
	Hold(EKeys::RightMouseButton);
	TestEqual(TEXT("Right click casts the flame wave"), Test.Count<AMageFlameWave>(), 1);
	Hold(EKeys::Q);
	TestEqual(TEXT("Q casts the explosion"), Test.Count<AMageFireZone>(), 1);
	Hold(EKeys::E);
	TestEqual(TEXT("E casts the meteors"), Test.Count<AMageMeteorShower>(), 1);

	// Held for 1 second with a cooldown of 0.4: casts at 0, 0.4 and 0.8
	Test.Advance(2.5f);
	TestEqual(TEXT("No projectiles left"), Test.Count<AMageProjectile>(), 0);
	Player->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton, IE_Pressed, 1.0f));
	Test.Advance(1.0f);
	Player->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton, IE_Released, 0.0f));
	TestEqual(TEXT("Holding left click keeps casting"), Test.Count<AMageProjectile>(), 3);
	Test.Advance(0.6f);
	TestEqual(TEXT("Releasing left click stops casting"), Test.Count<AMageProjectile>(), 3);

	const USpringArmComponent* Boom = Mage->FindComponentByClass<USpringArmComponent>();
	auto Scroll = [&](float Steps, int32 Times)
	{
		for (int32 Index = 0; Index < Times; ++Index)
		{
			Player->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseWheelAxis, IE_Axis, Steps, 1));
			Test.Advance(0.05f);
		}
		Test.Advance(2.0f);
		return FMath::RoundToInt(Boom->TargetArmLength);
	};
	Test.Advance(3.0f);
	Hold(EKeys::Two);
	TestTrue(TEXT("Key 2 changes to water"), Mage->GetBuild() == FMageBuild(EMageClass::Water));
	TestTrue(TEXT("The controller remembers the class"), Player->Build == FMageBuild(EMageClass::Water));
	Hold(EKeys::LeftMouseButton);
	TestEqual(TEXT("Water basic"), Test.Count<AMageWaterBall>(), 1);
	Hold(EKeys::RightMouseButton);
	TestEqual(TEXT("Water special"), Test.Count<AMageWaterWave>(), 1);
	Hold(EKeys::One);
	TestTrue(TEXT("Key 1 changes back to fire"), Mage->GetBuild() == FMageBuild(EMageClass::Fire));
	TestFalse(TEXT("Changing class does not reset the cooldown"), Mage->ActivateSlot(EMageAbilitySlot::Strong));

	Test.Advance(5.0f);
	Hold(EKeys::Three);
	TestTrue(TEXT("Key 3 changes to earth"), Mage->GetBuild() == FMageBuild(EMageClass::Earth));
	Hold(EKeys::LeftMouseButton);
	TestEqual(TEXT("Earth basic"), Test.Count<AMageRock>(), 1);
	Hold(EKeys::RightMouseButton);
	TestEqual(TEXT("Earth special"), Test.Count<AMageBoulders>(), 1);

	Test.Advance(5.0f);
	Hold(EKeys::Four);
	TestTrue(TEXT("Key 4 changes to wind"), Mage->GetBuild() == FMageBuild(EMageClass::Wind));
	Hold(EKeys::LeftMouseButton);
	TestEqual(TEXT("Wind basic"), Test.Count<AMageWindBlade>(), 1);
	Hold(EKeys::RightMouseButton);
	TestEqual(TEXT("Wind special"), Test.Count<AMageGust>(), 1);

	TestEqual(TEXT("One step up zooms in"), Scroll(1.0f, 1), 980);
	TestEqual(TEXT("One step down zooms out"), Scroll(-1.0f, 1), 1100);
	TestEqual(TEXT("Closest zoom"), Scroll(1.0f, 20), 500);
	TestEqual(TEXT("Farthest zoom"), Scroll(-1.0f, 20), 1800);

	Game->RemoveLocalPlayer(LocalPlayer);
	return true;
}

#endif
