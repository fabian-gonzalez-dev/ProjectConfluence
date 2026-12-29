#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "MageEffects.generated.h"

class AMageCharacterBase;

/** Instant damage */
UCLASS()
class UMageDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UMageDamageEffect();
};

/** Damage over time. Reapplying it refreshes the duration instead of adding up */
UCLASS()
class UMageBurnEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	static constexpr float TickInterval = 0.5f;
	UMageBurnEffect();
};

/** Multiplies movement speed for a while. Reapplying it refreshes the duration */
UCLASS()
class UMageSlowEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UMageSlowEffect();
};

/** Prevents walking. Apart from the slow, so that neither replaces the other */
UCLASS()
class UMageRootEffect : public UMageSlowEffect
{
	GENERATED_BODY()
};

/** Ignores harmful effects while it lasts */
UCLASS()
class UMageInvulnerableEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UMageInvulnerableEffect();
};

/** Generic cooldown. Each ability supplies its own duration and tag */
UCLASS()
class UMageCooldownEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UMageCooldownEffect();
};

/** Server-side helpers to apply combat effects. Source may be null (e.g. the caster already died) */
namespace MageCombat
{
	void ApplyDamage(AMageCharacterBase* Source, AMageCharacterBase* Target, float Amount);
	void ApplyBurn(AMageCharacterBase* Source, AMageCharacterBase* Target, float DamagePerSecond, float Duration);
	void ApplySlow(AMageCharacterBase* Source, AMageCharacterBase* Target, float SpeedMultiplier, float Duration);

	void ApplyRoot(AMageCharacterBase* Source, AMageCharacterBase* Target, float Duration);

	/** Throws the target about 4 meters in a horizontal direction. The same for every strong attack */
	void Knockback(AMageCharacterBase* Target, const FVector& Direction);

	/** Throws the target with the given velocity */
	void Push(AMageCharacterBase* Target, const FVector& Velocity);

	/** Drags the target horizontally towards a point, without going past it. Slides along walls and other characters */
	void Pull(AMageCharacterBase* Target, const FVector& Center, float Distance);

	/** Living enemies of the caster within a horizontal radius. Empty if the caster is gone */
	TArray<AMageCharacterBase*> FindEnemies(const AMageCharacterBase* Caster, const FVector& Center, float Radius);

	void ApplyInvulnerability(AMageCharacterBase* Target, float Duration);
}
