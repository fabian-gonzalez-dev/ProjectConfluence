#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "MageCharacterBase.generated.h"

class UAbilitySystemComponent;
class UMageAttributeSet;
enum class EMageItemSlot : uint8;
struct FOnAttributeChangeData;

/** Anything with health that takes part in combat: players and enemies */
UCLASS(Abstract)
class AMageCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:

	AMageCharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	const UMageAttributeSet* GetAttributes() const { return Attributes; }

	bool IsAlive() const { return !bDead; }

	/** Before levels, equipment and tiers */
	float GetInitialHealth() const { return InitialHealth; }

	/** Players only fight enemies and vice versa, so there is no friendly fire */
	bool IsHostileTo(const AMageCharacterBase* Other) const { return Other && Other->bIsEnemy != bIsEnemy; }

	/** Improvement given by the equipment. Monsters have none */
	virtual float GetItemBonus(EMageItemSlot Slot) const { return 0.0f; }

	/** Whether hits can throw it */
	virtual bool CanBePushed() const { return true; }

	/** Server only. Called when health reaches zero */
	void Die();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void PostInitializeComponents() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;

	/** Server only. What happens after dying: respawn, removal... */
	virtual void OnDied() {}

	/** Server only. Multiplies the walking speed on top of any slow */
	void SetSpeedFactor(float Factor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mage")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UMageAttributeSet> Attributes;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="1"))
	float InitialHealth = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage", meta=(ClampMin="0"))
	float InitialMoveSpeed = 500.0f;

	bool bIsEnemy = false;

private:

	UFUNCTION()
	void OnRep_Dead();

	void UpdateWalkSpeed();
	void OnMoveSpeedChanged(const FOnAttributeChangeData& Data);

	UPROPERTY(ReplicatedUsing=OnRep_Dead)
	bool bDead = false;

	float SpeedFactor = 1.0f;
};
