#include "MageEffects.h"
#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "MageAttributeSet.h"
#include "MageCharacterBase.h"
#include "MageItems.h"
#include "MageTags.h"

namespace
{
	FGameplayEffectModifierMagnitude SetByCaller(const FGameplayTag& Tag)
	{
		FSetByCallerFloat Value;
		Value.DataTag = Tag;
		return FGameplayEffectModifierMagnitude(Value);
	}

	void AddModifier(UGameplayEffect& Effect, const FGameplayAttribute& Attribute, EGameplayModOp::Type Op, const FGameplayTag& MagnitudeTag)
	{
		FGameplayModifierInfo& Modifier = Effect.Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = Op;
		Modifier.ModifierMagnitude = SetByCaller(MagnitudeTag);
	}

	void RefreshInsteadOfStacking(UGameplayEffect& Effect)
	{
		// The engine only exposes a getter as replacement, there is no setter for native effects yet
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		Effect.StackingType = EGameplayEffectStackingType::AggregateByTarget;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		Effect.StackLimitCount = 1;
		Effect.StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
		// Otherwise an effect reapplied faster than its period would never tick
		Effect.StackPeriodResetPolicy = EGameplayEffectStackingPeriodPolicy::NeverReset;
	}

	bool CanBeHarmed(const AMageCharacterBase* Target)
	{
		return IsValid(Target) && Target->HasAuthority() && Target->IsAlive()
			&& !Target->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Invulnerable);
	}

	void ApplyEffect(AMageCharacterBase* Source, AMageCharacterBase* Target, TSubclassOf<UGameplayEffect> EffectClass,
		const FGameplayTag& MagnitudeTag, float Magnitude, float Duration = 0.0f, const FGameplayTag& GrantedTag = FGameplayTag())
	{
		if (!CanBeHarmed(Target))
		{
			return;
		}

		UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
		UAbilitySystemComponent* SourceASC = IsValid(Source) ? Source->GetAbilitySystemComponent() : TargetASC;

		const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(EffectClass, 1.0f, SourceASC->MakeEffectContext());
		if (!Spec.IsValid())
		{
			return;
		}

		Spec.Data->SetSetByCallerMagnitude(MagnitudeTag, Magnitude);
		if (Duration > 0.0f)
		{
			Spec.Data->SetSetByCallerMagnitude(MageTags::Data_Duration, Duration);
		}
		if (GrantedTag.IsValid())
		{
			Spec.Data->DynamicGrantedTags.AddTag(GrantedTag);
		}

		SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
	}
}

UMageDamageEffect::UMageDamageEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddModifier(*this, UMageAttributeSet::GetDamageAttribute(), EGameplayModOp::Additive, MageTags::Data_Damage);
}

UMageBurnEffect::UMageBurnEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = SetByCaller(MageTags::Data_Duration);
	Period = FScalableFloat(TickInterval);
	bExecutePeriodicEffectOnApplication = false;
	AddModifier(*this, UMageAttributeSet::GetDamageAttribute(), EGameplayModOp::Additive, MageTags::Data_Damage);
	RefreshInsteadOfStacking(*this);
}

UMageSlowEffect::UMageSlowEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = SetByCaller(MageTags::Data_Duration);
	AddModifier(*this, UMageAttributeSet::GetMoveSpeedAttribute(), EGameplayModOp::Multiplicitive, MageTags::Data_SpeedMultiplier);
	RefreshInsteadOfStacking(*this);
}

UMageInvulnerableEffect::UMageInvulnerableEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = SetByCaller(MageTags::Data_Duration);
}

UMageCooldownEffect::UMageCooldownEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = SetByCaller(MageTags::Data_Duration);
}

UMageCostEffect::UMageCostEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	AddModifier(*this, UMageAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, MageTags::Data_Mana);
}

void MageCombat::ApplyDamage(AMageCharacterBase* Source, AMageCharacterBase* Target, float Amount)
{
	if (IsValid(Source) && FMath::FRand() < Source->GetItemBonus(EMageItemSlot::Hat))
	{
		Amount *= MageItems::CriticalMultiplier;
	}
	if (IsValid(Target))
	{
		Amount *= 1.0f - FMath::Min(Target->GetItemBonus(EMageItemSlot::Robe), 0.6f);
	}
	ApplyEffect(Source, Target, UMageDamageEffect::StaticClass(), MageTags::Data_Damage, Amount);
}

void MageCombat::ApplyBurn(AMageCharacterBase* Source, AMageCharacterBase* Target, float DamagePerSecond, float Duration)
{
	ApplyEffect(Source, Target, UMageBurnEffect::StaticClass(), MageTags::Data_Damage,
		DamagePerSecond * UMageBurnEffect::TickInterval, Duration, MageTags::State_Burning);
}

void MageCombat::ApplySlow(AMageCharacterBase* Source, AMageCharacterBase* Target, float SpeedMultiplier, float Duration)
{
	ApplyEffect(Source, Target, UMageSlowEffect::StaticClass(), MageTags::Data_SpeedMultiplier,
		SpeedMultiplier, Duration, MageTags::State_Slowed);
}

void MageCombat::Knockback(AMageCharacterBase* Target, const FVector& Direction)
{
	Push(Target, Direction.GetSafeNormal2D() * 900.0f + FVector(0.0f, 0.0f, 220.0f));
}

void MageCombat::Push(AMageCharacterBase* Target, const FVector& Velocity)
{
	if (CanBeHarmed(Target) && Target->CanBePushed())
	{
		Target->LaunchCharacter(Velocity, true, true);
	}
}

TArray<AMageCharacterBase*> MageCombat::FindEnemies(const AMageCharacterBase* Caster, const FVector& Center, float Radius)
{
	TArray<AMageCharacterBase*> Enemies;
	if (!IsValid(Caster))
	{
		return Enemies;
	}

	for (AMageCharacterBase* Character : TActorRange<AMageCharacterBase>(Caster->GetWorld()))
	{
		const FVector Offset = Character->GetActorLocation() - Center;
		if (Character->IsAlive() && Caster->IsHostileTo(Character)
			&& Offset.Size2D() <= Radius + Character->GetSimpleCollisionRadius() && FMath::Abs(Offset.Z) <= 200.0f)
		{
			Enemies.Add(Character);
		}
	}
	return Enemies;
}

void MageCombat::ApplyInvulnerability(AMageCharacterBase* Target, float Duration)
{
	ApplyEffect(nullptr, Target, UMageInvulnerableEffect::StaticClass(), MageTags::Data_Duration, Duration, 0.0f, MageTags::State_Invulnerable);
}

void MageCombat::HealFully(AMageCharacterBase* Target)
{
	if (Target && Target->HasAuthority() && Target->IsAlive())
	{
		Target->GetAbilitySystemComponent()->SetNumericAttributeBase(UMageAttributeSet::GetHealthAttribute(), Target->GetAttributes()->GetMaxHealth());
		Target->GetAbilitySystemComponent()->SetNumericAttributeBase(UMageAttributeSet::GetManaAttribute(), Target->GetAttributes()->GetMaxMana());
	}
}
