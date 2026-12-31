#include "MageCharacter.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "MageAltar.h"
#include "MageAttributeSet.h"
#include "MageGameMode.h"
#include "MageOutfit.h"
#include "MagePlayerController.h"
#include "MagePlayerState.h"
#include "MageResourceNode.h"
#include "MageTags.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AMageCharacter::AMageCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// The owner gets full effect info (cooldowns), everyone else only what they need to see
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// Always face the cursor. The control rotation reaches the server along with the movement
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMesh(Manny.Object);
	GetMesh()->SetAnimInstanceClass(Animation.Class);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(-55.0f, 0.0f, 0.0f));
	CameraBoom->TargetArmLength = 1100.0f;
	CameraBoom->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	Outfit = CreateDefaultSubobject<UMageOutfit>(TEXT("Outfit"));
}

void AMageCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		RefreshStats(EMageRefill::Full);
	}
}

void AMageCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	const AMagePlayerController* Player = Cast<AMagePlayerController>(NewController);
	SetBuild(Player ? Player->Build : FMageBuild(Build));
	RefreshStats(EMageRefill::Full);
}

int32 AMageCharacter::GetMageLevel() const
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	return State ? State->GetMageLevel() : 1;
}

float AMageCharacter::GetItemBonus(EMageItemSlot Slot) const
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	return State ? State->GetBonus(Slot) : 0.0f;
}

void AMageCharacter::RefreshStats(EMageRefill Refill)
{
	if (!HasAuthority() || !IsAlive())
	{
		return;
	}

	const int32 LevelsGained = GetMageLevel() - 1;
	auto Apply = [&](const FGameplayAttribute& Max, const FGameplayAttribute& Current, float NewMax)
	{
		const float Gained = Refill == EMageRefill::Gained ? FMath::Max(NewMax - AbilitySystem->GetNumericAttributeBase(Max), 0.0f) : 0.0f;
		const float Value = AbilitySystem->GetNumericAttributeBase(Current);
		AbilitySystem->SetNumericAttributeBase(Max, NewMax);
		AbilitySystem->SetNumericAttributeBase(Current, Refill == EMageRefill::Full ? NewMax : FMath::Min(Value + Gained, NewMax));
	};
	Apply(UMageAttributeSet::GetMaxHealthAttribute(), UMageAttributeSet::GetHealthAttribute(), InitialHealth + HealthPerLevel * LevelsGained + GetItemBonus(EMageItemSlot::LifeRing));
	Apply(UMageAttributeSet::GetMaxManaAttribute(), UMageAttributeSet::GetManaAttribute(), InitialMana + ManaPerLevel * LevelsGained + GetItemBonus(EMageItemSlot::ManaRing));
	AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetMoveSpeedAttribute(), InitialMoveSpeed * (1.0f + GetItemBonus(EMageItemSlot::Boots)));
}

void AMageCharacter::RegenerateMana(float DeltaSeconds)
{
	// In steps, so that it is not sent over the network every frame
	constexpr float Step = 0.25f;
	PendingManaTime += DeltaSeconds;
	if (PendingManaTime >= Step)
	{
		const float Mana = AbilitySystem->GetNumericAttributeBase(UMageAttributeSet::GetManaAttribute());
		AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetManaAttribute(), Mana + ManaPerSecond * (1.0f + GetItemBonus(EMageItemSlot::Amulet)) * PendingManaTime);
		PendingManaTime = 0.0f;
	}
}

double AMageCharacter::GetServerTime() const
{
	const AGameStateBase* Game = GetWorld()->GetGameState();
	return Game ? Game->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

float AMageCharacter::GetMealCooldown() const
{
	return FMath::Max(static_cast<float>(NextMealTime - GetServerTime()), 0.0f);
}

void AMageCharacter::ServerEat_Implementation()
{
	// With full life it would be wasted
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (State && IsAlive() && GetMealCooldown() <= 0.0f && Attributes->GetHealth() < Attributes->GetMaxHealth() && State->TakeDish())
	{
		NextMealTime = GetServerTime() + MageFood::MealCooldown;
		MealLeft = MageFood::HealingTime;
		MealHealing = MageFood::GetHealedLife(State->GetTrade(EMageTrade::Cooking).Level);
	}
}

void AMageCharacter::HealFromMeal(float DeltaSeconds)
{
	if (MealLeft <= 0.0f)
	{
		return;
	}

	// In steps, like the mana
	const float Time = FMath::Min(DeltaSeconds, MealLeft);
	MealLeft -= Time;
	PendingMealTime += Time;
	if (PendingMealTime >= 0.25f || MealLeft <= 0.0f)
	{
		const float Healed = Attributes->GetMaxHealth() * MealHealing * PendingMealTime / MageFood::HealingTime;
		AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetHealthAttribute(),
			FMath::Min(AbilitySystem->GetNumericAttributeBase(UMageAttributeSet::GetHealthAttribute()) + Healed, Attributes->GetMaxHealth()));
		PendingMealTime = 0.0f;
	}
}

void AMageCharacter::StartGathering(AMageResourceNode* Node)
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	// A second click does not start over
	if (!HasAuthority() || !IsAlive() || !State || !Node || Node == Gathering || !Node->IsInReach(this) || !Node->IsReadyFor(this))
	{
		return;
	}
	if (!State->HasRoomFor(FMageItem::MakeStack(Node->GetResource(), Node->Tier, MageResources::GatheredAmount)))
	{
		if (AMagePlayerController* Player = Cast<AMagePlayerController>(Controller))
		{
			Player->ClientWarn(TEXT("The bag is full"));
		}
		return;
	}

	Gathering = Node;
	GatheringPlace = GetActorLocation();
	GatheringStart = GetServerTime();
	GatheringEnd = GatheringStart + MageResources::GetGatheringTime(State->GetTrade(Node->GetTrade()).Level);
	ForceNetUpdate();
}

void AMageCharacter::StopGathering()
{
	if (HasAuthority() && Gathering)
	{
		Gathering = nullptr;
		ForceNetUpdate();
	}
}

float AMageCharacter::GetGatheringProgress() const
{
	return Gathering && GatheringEnd > GatheringStart ? FMath::Clamp(static_cast<float>((GetServerTime() - GatheringStart) / (GatheringEnd - GatheringStart)), 0.0f, 1.0f) : 0.0f;
}

void AMageCharacter::UpdateGathering()
{
	if (!Gathering)
	{
		return;
	}

	// With some margin, because it may have been still stopping when it started
	if (!IsValid(Gathering) || FVector::Dist2D(GetActorLocation(), GatheringPlace) > 80.0)
	{
		StopGathering();
	}
	else if (GetServerTime() >= GatheringEnd)
	{
		if (!Gathering->Gather(this, FMath::FRand()))
		{
			if (AMagePlayerController* Player = Cast<AMagePlayerController>(Controller))
			{
				Player->ClientWarn(TEXT("The bag is full"));
			}
		}
		StopGathering();
	}
}

void AMageCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMageCharacter, Build);
	DOREPLIFETIME_CONDITION(AMageCharacter, NextMealTime, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMageCharacter, Gathering, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMageCharacter, GatheringStart, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AMageCharacter, GatheringEnd, COND_OwnerOnly);
}

void AMageCharacter::SetBuild(const FMageBuild& NewBuild)
{
	// Cooldowns are effects, not abilities, so changing them does not reset it. Possession can happen more than once
	Build = NewBuild;
	for (int32 Index = 0; Index < static_cast<int32>(EMageAbilitySlot::Count); ++Index)
	{
		const EMageAbilitySlot Slot = static_cast<EMageAbilitySlot>(Index);
		const TSubclassOf<UMageAbility> Ability = MageClasses::GetSlot(Build, Slot).Ability;
		const FGameplayAbilitySpec* Current = FindSlot(Slot);
		if (Current && Current->Ability && Current->Ability->GetClass() == Ability)
		{
			continue;
		}
		if (Current)
		{
			AbilitySystem->ClearAbility(Current->Handle);
		}
		AbilitySystem->GiveAbility(FGameplayAbilitySpec(Ability, 1, Index));
	}
}

void AMageCharacter::OnSelectClass(EMageClass NewClass)
{
	ServerSelectClass(NewClass);
}

void AMageCharacter::ServerSelectClass_Implementation(EMageClass NewClass)
{
	// The others are added at the altar
	if (IsAlive() && MageClasses::IsBasic(NewClass))
	{
		ChooseBuild(NewClass);
	}
}

void AMageCharacter::ChooseBuild(const FMageBuild& NewBuild)
{
	SetBuild(NewBuild);
	if (AMagePlayerController* Player = Cast<AMagePlayerController>(Controller))
	{
		Player->Build = Build;
	}
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->SetBuild(Build);
	}
}

void AMageCharacter::ServerAddElement_Implementation(EMageClass Element, EMageClass JoinedTo)
{
	const AMageAltar* Altar = AMageAltar::FindNear(this);
	if (Altar && IsAlive() && Build.CanAdd(Element, JoinedTo) && GetMageLevel() >= Altar->GetRequiredLevel(Build.Elements.Num()))
	{
		FMageBuild NewBuild = Build;
		NewBuild.Add(Element, JoinedTo);
		ChooseBuild(NewBuild);
	}
}

void AMageCharacter::ServerChangeElement_Implementation(EMageClass Old, EMageClass New)
{
	const AMageAltar* Altar = AMageAltar::FindNear(this);
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	// The gold goes last, so that it is not spent if something else fails
	if (Altar && State && IsAlive() && Build.CanChange(Old, New) && State->SpendGold(Altar->GetChangePrice(GetMageLevel())))
	{
		FMageBuild NewBuild = Build;
		NewBuild.Change(Old, New);
		ChooseBuild(NewBuild);
	}
}

void AMageCharacter::ServerChooseAbility_Implementation(EMageAbilitySlot Slot, EMageClass Source)
{
	if (AMageAltar::FindNear(this) && IsAlive() && Slot < EMageAbilitySlot::Count && Build.HasSource(Source))
	{
		FMageBuild NewBuild = Build;
		NewBuild.Sources[static_cast<int32>(Slot)] = Source;
		ChooseBuild(NewBuild);
	}
}

void AMageCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const AMagePlayerController* Player = Cast<AMagePlayerController>(Controller); Player && Player->IsLocalController())
	{
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, Player->GetCameraDistance(), DeltaSeconds, 10.0f);
	}

	if (HasAuthority() && IsAlive())
	{
		RegenerateMana(DeltaSeconds);
		HealFromMeal(DeltaSeconds);
		UpdateGathering();
	}

	if (const AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		Outfit->Show(GetMesh(), State->GetEquipment());
	}

	// Blinks while nothing can hurt it, with what it wears
	const bool bInvulnerable = AbilitySystem->HasMatchingGameplayTag(MageTags::State_Invulnerable);
	GetMesh()->SetVisibility(!bInvulnerable || FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.2) < 0.12, true);

	if (IsLocallyControlled() && IsAlive())
	{
		const FVector Direction = GetAimPoint() - GetActorLocation();
		if (Direction.SizeSquared2D() > FMath::Square(10.0f))
		{
			Controller->SetControlRotation(FRotator(0.0f, Direction.Rotation().Yaw, 0.0f));
		}
	}
}

FVector AMageCharacter::GetAimPoint() const
{
	FVector Origin, Direction;
	const APlayerController* Player = Cast<APlayerController>(Controller);
	if (Player && Player->DeprojectMousePositionToWorld(Origin, Direction) && Direction.Z < -UE_KINDA_SMALL_NUMBER)
	{
		return Origin + Direction * ((GetActorLocation().Z - Origin.Z) / Direction.Z);
	}

	// Cursor outside of the window: keep aiming ahead
	return GetActorLocation() + GetActorForwardVector() * 600.0f;
}

const FGameplayAbilitySpec* AMageCharacter::FindSlot(EMageAbilitySlot Slot) const
{
	return AbilitySystem->GetActivatableAbilities().FindByPredicate([Slot](const FGameplayAbilitySpec& Spec)
	{
		return Spec.InputID == static_cast<int32>(Slot);
	});
}

bool AMageCharacter::ActivateSlot(EMageAbilitySlot Slot)
{
	const FGameplayAbilitySpec* Spec = FindSlot(Slot);
	return Spec && AbilitySystem->TryActivateAbility(Spec->Handle);
}

float AMageCharacter::GetSlotCooldown(EMageAbilitySlot Slot, float& OutDuration) const
{
	float Remaining = 0.0f;
	OutDuration = 0.0f;
	if (const FGameplayAbilitySpec* Spec = FindSlot(Slot))
	{
		Spec->Ability->GetCooldownTimeRemainingAndDuration(Spec->Handle, AbilitySystem->AbilityActorInfo.Get(), Remaining, OutDuration);
	}
	return Remaining;
}

void AMageCharacter::CreateInput()
{
	InputMapping = NewObject<UInputMappingContext>(this);

	MoveAction = NewObject<UInputAction>(this);
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	ZoomAction = NewObject<UInputAction>(this);
	ZoomAction->ValueType = EInputActionValueType::Axis1D;
	FireAction = NewObject<UInputAction>(this);
	WaterAction = NewObject<UInputAction>(this);
	EarthAction = NewObject<UInputAction>(this);
	WindAction = NewObject<UInputAction>(this);

	// X is right and Y is forward
	auto MapMove = [this](const FKey& Key, bool bForwardAxis, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = InputMapping->MapKey(MoveAction, Key);
		if (bForwardAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputMapping));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);

	// In the order of EMageAbilitySlot
	CastActions.Reset();
	for (const FKey& Key : {EKeys::LeftMouseButton, EKeys::RightMouseButton, EKeys::Q, EKeys::E})
	{
		UInputAction* Action = NewObject<UInputAction>(this);
		InputMapping->MapKey(Action, Key);
		CastActions.Add(Action);
	}
	InputMapping->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	InputMapping->MapKey(FireAction, EKeys::One);
	InputMapping->MapKey(WaterAction, EKeys::Two);
	InputMapping->MapKey(EarthAction, EKeys::Three);
	InputMapping->MapKey(WindAction, EKeys::Four);
}

void AMageCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateInput();

	const APlayerController* Player = Cast<APlayerController>(Controller);
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = Player ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()) : nullptr)
	{
		// Drops the mapping of the previous body after a respawn
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(InputMapping, 0);
	}

	// "Triggered" fires every frame while held, so holding the button keeps casting as soon as the cooldown ends
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMageCharacter::OnMove);
	for (int32 Slot = 0; Slot < CastActions.Num(); ++Slot)
	{
		Input->BindAction(CastActions[Slot], ETriggerEvent::Triggered, this, &AMageCharacter::OnCast, static_cast<EMageAbilitySlot>(Slot));
	}
	Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AMageCharacter::OnZoom);
	Input->BindAction(FireAction, ETriggerEvent::Started, this, &AMageCharacter::OnSelectClass, EMageClass::Fire);
	Input->BindAction(WaterAction, ETriggerEvent::Started, this, &AMageCharacter::OnSelectClass, EMageClass::Water);
	Input->BindAction(EarthAction, ETriggerEvent::Started, this, &AMageCharacter::OnSelectClass, EMageClass::Earth);
	Input->BindAction(WindAction, ETriggerEvent::Started, this, &AMageCharacter::OnSelectClass, EMageClass::Wind);
}

void AMageCharacter::OnMove(const FInputActionValue& Value)
{
	// Relative to the camera, which never rotates
	const FVector2D Input = Value.Get<FVector2D>().GetClampedToMaxSize(1.0);
	AddMovementInput(FVector::ForwardVector, Input.Y);
	AddMovementInput(FVector::RightVector, Input.X);
}

void AMageCharacter::OnCast(EMageAbilitySlot Slot)
{
	ActivateSlot(Slot);
}

void AMageCharacter::OnZoom(const FInputActionValue& Value)
{
	if (AMagePlayerController* Player = Cast<AMagePlayerController>(Controller))
	{
		Player->ZoomCamera(Value.Get<float>());
	}
}

void AMageCharacter::OnDied()
{
	if (AMageGameMode* GameMode = GetWorld()->GetAuthGameMode<AMageGameMode>())
	{
		GameMode->ScheduleRespawn(Controller);
	}
}
