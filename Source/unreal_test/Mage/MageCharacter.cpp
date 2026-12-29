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
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "MageGameMode.h"
#include "MagePlayerController.h"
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
}

void AMageCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	const AMagePlayerController* Player = Cast<AMagePlayerController>(NewController);
	SetMageClass(Player ? Player->MageClass : MageClass);
}

void AMageCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMageCharacter, MageClass);
}

void AMageCharacter::SetMageClass(EMageClass NewClass)
{
	// Possession can happen more than once
	if (NewClass == MageClass && FindSlot(EMageAbilitySlot::Basic))
	{
		return;
	}

	// Cooldowns are effects, not abilities, so changing class does not reset them
	MageClass = NewClass;
	const FMageClassInfo Info = MageClasses::GetInfo(MageClass);
	AbilitySystem->ClearAllAbilities();
	AbilitySystem->GiveAbility(FGameplayAbilitySpec(Info.Basic, 1, static_cast<int32>(EMageAbilitySlot::Basic)));
	AbilitySystem->GiveAbility(FGameplayAbilitySpec(Info.Special, 1, static_cast<int32>(EMageAbilitySlot::Special)));
}

void AMageCharacter::OnSelectClass(EMageClass NewClass)
{
	ServerSelectClass(NewClass);
}

void AMageCharacter::ServerSelectClass_Implementation(EMageClass NewClass)
{
	if (!IsAlive())
	{
		return;
	}

	SetMageClass(NewClass);
	if (AMagePlayerController* Player = Cast<AMagePlayerController>(Controller))
	{
		Player->MageClass = NewClass;
	}
}

void AMageCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const AMagePlayerController* Player = Cast<AMagePlayerController>(Controller); Player && Player->IsLocalController())
	{
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, Player->GetCameraDistance(), DeltaSeconds, 10.0f);
	}

	// Blinks while nothing can hurt it
	const bool bInvulnerable = AbilitySystem->HasMatchingGameplayTag(MageTags::State_Invulnerable);
	GetMesh()->SetVisibility(!bInvulnerable || FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.2) < 0.12);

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
	BasicAction = NewObject<UInputAction>(this);
	SpecialAction = NewObject<UInputAction>(this);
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

	InputMapping->MapKey(BasicAction, EKeys::LeftMouseButton);
	InputMapping->MapKey(SpecialAction, EKeys::RightMouseButton);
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
	Input->BindAction(BasicAction, ETriggerEvent::Triggered, this, &AMageCharacter::OnBasic);
	Input->BindAction(SpecialAction, ETriggerEvent::Triggered, this, &AMageCharacter::OnSpecial);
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

void AMageCharacter::OnBasic()
{
	ActivateSlot(EMageAbilitySlot::Basic);
}

void AMageCharacter::OnSpecial()
{
	ActivateSlot(EMageAbilitySlot::Special);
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
