#include "MageCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MageAttributeSet.h"
#include "Net/UnrealNetwork.h"

AMageCharacterBase::AMageCharacterBase()
{
	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);

	Attributes = CreateDefaultSubobject<UMageAttributeSet>(TEXT("Attributes"));
}

UAbilitySystemComponent* AMageCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void AMageCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMageCharacterBase, bDead);
}

void AMageCharacterBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}

	AbilitySystem->InitAbilityActorInfo(this, this);
	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UMageAttributeSet::GetMoveSpeedAttribute())
		.AddUObject(this, &AMageCharacterBase::OnMoveSpeedChanged);

	if (HasAuthority())
	{
		AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetMaxHealthAttribute(), InitialHealth);
		AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetHealthAttribute(), InitialHealth);
		AbilitySystem->SetNumericAttributeBase(UMageAttributeSet::GetMoveSpeedAttribute(), InitialMoveSpeed);
	}
}

void AMageCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// The ability system caches the controller, so it has to be refreshed when it changes
	AbilitySystem->InitAbilityActorInfo(this, this);
}

void AMageCharacterBase::OnRep_Controller()
{
	Super::OnRep_Controller();

	AbilitySystem->InitAbilityActorInfo(this, this);
}

void AMageCharacterBase::OnMoveSpeedChanged(const FOnAttributeChangeData& Data)
{
	UpdateWalkSpeed();
}

void AMageCharacterBase::SetSpeedFactor(float Factor)
{
	SpeedFactor = Factor;
	UpdateWalkSpeed();
}

void AMageCharacterBase::UpdateWalkSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = Attributes->GetMoveSpeed() * SpeedFactor;
}

void AMageCharacterBase::Die()
{
	if (!HasAuthority() || bDead)
	{
		return;
	}

	bDead = true;
	OnRep_Dead();
	OnDied();
}

void AMageCharacterBase::OnRep_Dead()
{
	if (bDead)
	{
		SetActorEnableCollision(false);
		SetActorHiddenInGame(true);
		GetCharacterMovement()->DisableMovement();
	}
}
