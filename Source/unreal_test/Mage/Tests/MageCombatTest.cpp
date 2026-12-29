#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/WorldSettings.h"
#include "MageAbility.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageFireZone.h"
#include "MagePlayerController.h"
#include "MageProjectile.h"
#include "MageSlime.h"
#include "MageTags.h"
#include "UObject/UObjectIterator.h"

namespace
{
	/** Empty game world that is advanced by hand */
	struct FTestWorld
	{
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
	// Design rule: the basic of every class has the same damage and rate, without exceptions
	int32 Checked = 0;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (It->IsChildOf<UMageBasicAbility>() && !It->HasAnyClassFlags(CLASS_Abstract))
		{
			++Checked;
			for (const TCHAR* Name : {TEXT("Damage"), TEXT("Cooldown")})
			{
				const FFloatProperty* Property = FindFProperty<FFloatProperty>(UMageBasicAbility::StaticClass(), Name);
				TestEqual(FString::Printf(TEXT("%s of %s"), Name, *It->GetName()),
					Property->GetPropertyValue_InContainer(It->GetDefaultObject()),
					Property->GetPropertyValue_InContainer(GetDefault<UMageBasicAbility>()));
			}
		}
	}
	TestTrue(TEXT("At least one basic ability"), Checked > 0);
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

	// 30 from the explosion, then the burning ground finishes it off
	TestTrue(TEXT("Explosion cast"), Mage->ActivateSlot(EMageAbilitySlot::Special));
	TestEqual(TEXT("Explosion damage"), Slime->GetAttributes()->GetHealth(), 10.0f);
	Test.Advance(1.3f);
	TestFalse(TEXT("Slime burned to death"), Slime->IsAlive());
	TestEqual(TEXT("Mage unharmed"), Mage->GetAttributes()->GetHealth(), 100.0f);

	Test.Advance(3.0f);
	TestEqual(TEXT("Fire zone gone"), Test.Count<AMageFireZone>(), 0);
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
	TestEqual(TEXT("Right click casts the explosion"), Test.Count<AMageFireZone>(), 1);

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
	TestEqual(TEXT("One step up zooms in"), Scroll(1.0f, 1), 980);
	TestEqual(TEXT("One step down zooms out"), Scroll(-1.0f, 1), 1100);
	TestEqual(TEXT("Closest zoom"), Scroll(1.0f, 20), 500);
	TestEqual(TEXT("Farthest zoom"), Scroll(-1.0f, 20), 1800);

	Game->RemoveLocalPlayer(LocalPlayer);
	return true;
}

#endif
