#include "MageAbility.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "AbilitySystemComponent.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MageItems.h"
#include "MageProjectile.h"
#include "MageTags.h"

UMageAbility::UMageAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

UMageBasicAbility::UMageBasicAbility()
{
	bIsBasicAttack = true;
	Cooldown = 0.4f;
	Damage = 20.0f;
	ManaCost = 2.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Basic);
}

void UMageBasicAbility::ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint)
{
	SpawnEffect<AMageProjectile>(Caster, GetLaunchTransform(Caster, AimPoint), ProjectileClass);
}

UMageStrongAbility::UMageStrongAbility()
{
	Cooldown = 3.0f;
	Damage = 45.0f;
	ManaCost = 15.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Strong);
}

UMageAreaAbility::UMageAreaAbility()
{
	Cooldown = 8.0f;
	Damage = 40.0f;
	ManaCost = 25.0f;
	MaxRange = 1000.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Area);
}

UMageUltimateAbility::UMageUltimateAbility()
{
	Cooldown = 40.0f;
	Damage = 100.0f;
	ManaCost = 50.0f;
	MaxRange = 1000.0f;
	CooldownTags.AddTag(MageTags::Cooldown_Ultimate);
}

FTransform UMageAbility::GetFeetTransform(const AMageCharacterBase* Caster)
{
	return FTransform(Caster->GetActorLocation() - FVector(0.0f, 0.0f, Caster->GetSimpleCollisionHalfHeight()));
}

FTransform UMageAbility::GetLaunchTransform(const AMageCharacterBase* Caster, const FVector& AimPoint)
{
	FVector Direction = (AimPoint - Caster->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Caster->GetActorForwardVector();
	}

	// Below chest height so that it also hits small monsters
	return FTransform(Direction.Rotation(), Caster->GetActorLocation() + Direction * 60.0f - FVector(0.0f, 0.0f, 40.0f));
}

FVector UMageAbility::FindFloor(const FVector& Point) const
{
	FHitResult Hit;
	const FCollisionObjectQueryParams Floor(ECC_WorldStatic);
	return GetWorld()->LineTraceSingleByObjectType(Hit, Point, Point - FVector(0.0f, 0.0f, 1000.0f), Floor) ? Hit.ImpactPoint : Point;
}

bool UMageAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AMageCharacterBase* Caster = ActorInfo ? Cast<AMageCharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Caster && Caster->IsAlive() && Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UMageAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (AMageCharacter* Mage = Cast<AMageCharacter>(ActorInfo->AvatarActor.Get()))
	{
		Mage->StopGathering();
	}

	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	const FPredictionKey ActivationKey = ActivationInfo.GetActivationPredictionKey();

	if (!ActorInfo->IsLocallyControlled())
	{
		// Server running a remote player's ability: wait for that player's aim point
		AimReceivedHandle = ASC->AbilityTargetDataSetDelegate(Handle, ActivationKey).AddUObject(this, &UMageAbility::OnAimReceived);
		ASC->CallReplicatedTargetDataDelegatesIfSet(Handle, ActivationKey);
		return;
	}

	const AMageCharacter* Caster = Cast<AMageCharacter>(ActorInfo->AvatarActor.Get());
	const FVector AimPoint = Caster ? Caster->GetAimPoint() : ActorInfo->AvatarActor->GetActorLocation();

	if (ActorInfo->IsNetAuthority())
	{
		ExecuteAndEnd(AimPoint);
		return;
	}

	FScopedPredictionWindow PredictionWindow(ASC);

	FGameplayAbilityTargetData_LocationInfo* AimData = new FGameplayAbilityTargetData_LocationInfo();
	AimData->TargetLocation.LocationType = EGameplayAbilityTargetingLocationType::LiteralTransform;
	AimData->TargetLocation.LiteralTransform = FTransform(AimPoint);

	ASC->CallServerSetReplicatedTargetData(Handle, ActivationKey, FGameplayAbilityTargetDataHandle(AimData), FGameplayTag(), ASC->ScopedPredictionKey);

	// Only ends locally: the server ends its own copy once the aim point arrives
	EndAbility(Handle, ActorInfo, ActivationInfo, false, false);
}

void UMageAbility::OnAimReceived(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag)
{
	// Copied first, because consuming the replicated data may invalidate the reference
	const FGameplayAbilityTargetDataHandle AimData = Data;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	const FPredictionKey ActivationKey = CurrentActivationInfo.GetActivationPredictionKey();
	ASC->AbilityTargetDataSetDelegate(CurrentSpecHandle, ActivationKey).Remove(AimReceivedHandle);
	ASC->ConsumeClientReplicatedTargetData(CurrentSpecHandle, ActivationKey);

	const FGameplayAbilityTargetData* Aim = AimData.Get(0);
	const FVector AimPoint = Aim && Aim->HasEndPoint() ? Aim->GetEndPoint() : FVector(NAN);
	if (AimPoint.ContainsNaN())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	ExecuteAndEnd(AimPoint);
}

void UMageAbility::ExecuteAndEnd(const FVector& AimPoint)
{
	AMageCharacterBase* Caster = Cast<AMageCharacterBase>(GetAvatarActorFromActorInfo());
	if (Caster && Caster->IsAlive())
	{
		const FVector Origin = Caster->GetActorLocation();
		ExecuteOnServer(Caster, Origin + (AimPoint - Origin).GetClampedToMaxSize(MaxRange));
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

float UMageAbility::GetDamageFor(const AMageCharacterBase* Caster) const
{
	return Caster ? Damage * (1.0f + Caster->GetItemBonus(EMageItemSlot::Staff)) : Damage;
}

float UMageAbility::GetCooldownFor(const AMageCharacterBase* Caster) const
{
	if (!Caster)
	{
		return Cooldown;
	}
	return bIsBasicAttack ? Cooldown / (1.0f + Caster->GetItemBonus(EMageItemSlot::Gloves))
		: Cooldown * (1.0f - FMath::Min(Caster->GetItemBonus(EMageItemSlot::Grimoire), 0.6f));
}

bool UMageAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	return ActorInfo->AbilitySystemComponent->GetNumericAttribute(UMageAttributeSet::GetManaAttribute()) >= ManaCost;
}

void UMageAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UMageCostEffect::StaticClass());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(MageTags::Data_Mana, -ManaCost);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
	}
}

void UMageAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (Cooldown <= 0.0f)
	{
		return;
	}

	const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UMageCooldownEffect::StaticClass());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(MageTags::Data_Duration, GetCooldownFor(Cast<AMageCharacterBase>(ActorInfo->AvatarActor.Get())));
		Spec.Data->DynamicGrantedTags.AppendTags(CooldownTags);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
	}
}
