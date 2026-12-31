#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageCharacterBase.h"
#include "MageClasses.h"
#include "MageCharacter.generated.h"

class AMageResourceNode;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UMageOutfit;
class USpringArmComponent;
struct FInputActionValue;

/** What happens to the current life and mana when their maximum changes */
enum class EMageRefill : uint8
{
	/** Nothing, except that they cannot be above the maximum */
	None,
	/** The same amount that the maximum grew is added */
	Gained,
	Full
};

/** The player's mage: WASD to move, mouse to aim, left and right click, Q and E for the abilities, and wheel to zoom.
 *  Keys 1 to 4 start over with another element, as a testing aid until there is a real way to choose the first one */
UCLASS()
class AMageCharacter : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageCharacter();

	/** Point under the cursor, at the character's height. Only meaningful for the player who controls it */
	FVector GetAimPoint() const;

	bool ActivateSlot(EMageAbilitySlot Slot);

	/** Needs an altar near and enough level. The third element also needs to know which of the others it forms a pair with, and that cannot be changed later */
	UFUNCTION(Server, Reliable)
	void ServerAddElement(EMageClass Element, EMageClass JoinedTo);

	/** Needs an altar near. The new element takes the place of the old one */
	UFUNCTION(Server, Reliable)
	void ServerChangeElement(EMageClass Old, EMageClass New);

	/** Needs an altar near. The button casts the ability of that element or combination from now on */
	UFUNCTION(Server, Reliable)
	void ServerChooseAbility(EMageAbilitySlot Slot, EMageClass Source);

	/** Server only. Changes the abilities, and remembers it for the next bodies */
	void ChooseBuild(const FMageBuild& NewBuild);

	/** Server only. Applies the current level and equipment */
	void RefreshStats(EMageRefill Refill);

	/** Recovers life little by little, if there is a dish */
	void Eat() { ServerEat(); }

	/** Seconds until it is possible to eat again */
	float GetMealCooldown() const;

	/** Server only. It takes a while, and moving or casting interrupts it */
	void StartGathering(AMageResourceNode* Node);
	void StopGathering();

	/** What is being gathered, or null. Only its owner and the server know it */
	const AMageResourceNode* GetGathering() const { return Gathering; }
	/** From 0 to 1 */
	float GetGatheringProgress() const;

	/** Shared by all the computers */
	double GetServerTime() const;

	virtual float GetItemBonus(EMageItemSlot Slot) const override;

	int32 GetMageLevel() const;

	const FMageBuild& GetBuild() const { return Build; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Cooldown left, in seconds. Duration is that of the whole cooldown */
	float GetSlotCooldown(EMageAbilitySlot Slot, float& OutDuration) const;

protected:

	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void PostInitializeComponents() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnDied() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UCameraComponent> Camera;

	/** What it wears, on its body */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UMageOutfit> Outfit;

private:

	void CreateInput();
	void OnMove(const FInputActionValue& Value);
	void OnCast(EMageAbilitySlot Slot);
	void OnZoom(const FInputActionValue& Value);
	void OnSelectClass(EMageClass NewClass);

	UFUNCTION(Server, Reliable)
	void ServerEat();

	UFUNCTION(Server, Reliable)
	void ServerSelectClass(EMageClass NewClass);

	/** Server only. Replaces only the abilities that change */
	void SetBuild(const FMageBuild& NewBuild);

	void RegenerateMana(float DeltaSeconds);
	void HealFromMeal(float DeltaSeconds);
	void UpdateGathering();

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float InitialMana = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float HealthPerLevel = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ManaPerLevel = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ManaPerSecond = 8.0f;

	float PendingManaTime = 0.0f;

	/** Seconds of the last meal that are still to be healed */
	float MealLeft = 0.0f;
	float PendingMealTime = 0.0f;

	/** Part of the maximum life that the whole meal recovers */
	float MealHealing = 0.0f;

	/** In server time. Part of the body, so it resets on death like the other cooldowns */
	UPROPERTY(Replicated)
	double NextMealTime = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<AMageResourceNode> Gathering;

	/** In server time */
	UPROPERTY(Replicated)
	double GatheringStart = 0.0;

	UPROPERTY(Replicated)
	double GatheringEnd = 0.0;

	/** Where it was standing, to notice when it moves */
	FVector GatheringPlace = FVector::ZeroVector;

	UPROPERTY(Replicated)
	FMageBuild Build;

	const FGameplayAbilitySpec* FindSlot(EMageAbilitySlot Slot) const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	/** Indexed by EMageAbilitySlot */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> CastActions;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WaterAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> EarthAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WindAction;
};
