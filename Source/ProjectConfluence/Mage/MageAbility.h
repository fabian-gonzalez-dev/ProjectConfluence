#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/World.h"
#include "MageAbility.generated.h"

class AMageCharacterBase;
class AMageProjectile;

/** Input slot of an ability. Used as the InputID of the granted ability */
UENUM()
enum class EMageAbilitySlot : uint8
{
	/** Left click: light hit */
	Basic,
	/** Right click: heavy hit with knockback */
	Strong,
	/** Q: area damage */
	Area,
	/** E: large area */
	Ultimate,

	Count UMETA(Hidden)
};

/**
 *  Base for every "aim and shoot" ability.
 *  The owning client starts the cooldown right away and sends the aimed point; the effect itself only runs on the server.
 *  A new ability only needs to override ExecuteOnServer.
 */
UCLASS(Abstract)
class UMageAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:

	UMageAbility();

	virtual const FGameplayTagContainer* GetCooldownTags() const override { return &CooldownTags; }

	/** Of a certain caster, with their equipment */
	float GetDamageFor(const AMageCharacterBase* Caster) const;
	float GetCooldownFor(const AMageCharacterBase* Caster) const;
	float GetManaCost() const { return ManaCost; }

protected:

	/** Server only. AimPoint is already limited to MaxRange */
	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) {}

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

	/** Where something thrown towards the aimed point starts, facing it horizontally */
	static FTransform GetLaunchTransform(const AMageCharacterBase* Caster, const FVector& AimPoint);

	static FTransform GetFeetTransform(const AMageCharacterBase* Caster);

	/** Spawns what the ability creates, with its damage */
	template<typename T>
	void SpawnEffect(AMageCharacterBase* Caster, const FTransform& Transform, TSubclassOf<T> Class = T::StaticClass())
	{
		T* Effect = GetWorld()->SpawnActorDeferred<T>(Class, Transform, Caster, Caster, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Effect->Damage = GetDamageFor(Caster);
		Effect->FinishSpawning(Transform);
	}

	/** Floor below a point, or the point itself if there is none */
	FVector FindFloor(const FVector& Point) const;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="0"))
	float Cooldown = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="0"))
	float Damage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="0"))
	float ManaCost = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="0"))
	float MaxRange = 1200.0f;

	/** Must be set in the constructor */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FGameplayTagContainer CooldownTags;

	/** The gloves speed up the basic ability, and the grimoire all the others */
	bool bIsBasicAttack = false;

private:

	void OnAimReceived(const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag);
	void ExecuteAndEnd(const FVector& AimPoint);

	FDelegateHandle AimReceivedHandle;
};

/** Base for the basic ability of every class: throws a projectile. It is shared so that all of them deal the same damage at the same rate, without exceptions */
UCLASS(Abstract)
class UMageBasicAbility : public UMageAbility
{
	GENERATED_BODY()

public:

	UMageBasicAbility();

protected:

	virtual void ExecuteOnServer(AMageCharacterBase* Caster, const FVector& AimPoint) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<AMageProjectile> ProjectileClass;
};

/** Base for the right click of every class. Same damage, rate and knockback for all */
UCLASS(Abstract)
class UMageStrongAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageStrongAbility();
};

/** Base for the Q of every class. Same damage and rate for all. It is the total taken by an enemy that stays inside */
UCLASS(Abstract)
class UMageAreaAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageAreaAbility();
};

/** Base for the E of every class. Same damage and rate for all */
UCLASS(Abstract)
class UMageUltimateAbility : public UMageAbility
{
	GENERATED_BODY()
public:
	UMageUltimateAbility();
};
