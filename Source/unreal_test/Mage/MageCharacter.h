#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageCharacterBase.h"
#include "MageClasses.h"
#include "MageCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/** The player's mage: WASD to move, mouse to aim, left and right click, Q and E for the abilities, and wheel to zoom.
 *  Keys 1 to 4 change the class, as a testing aid until there is a real way to choose it */
UCLASS()
class AMageCharacter : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageCharacter();

	/** Point under the cursor, at the character's height. Only meaningful for the player who controls it */
	FVector GetAimPoint() const;

	bool ActivateSlot(EMageAbilitySlot Slot);

	EMageClass GetMageClass() const { return MageClass; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Cooldown left, in seconds. Duration is that of the whole cooldown */
	float GetSlotCooldown(EMageAbilitySlot Slot, float& OutDuration) const;

protected:

	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnDied() override;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UCameraComponent> Camera;

private:

	void CreateInput();
	void OnMove(const FInputActionValue& Value);
	void OnCast(EMageAbilitySlot Slot);
	void OnZoom(const FInputActionValue& Value);
	void OnSelectClass(EMageClass NewClass);

	UFUNCTION(Server, Reliable)
	void ServerSelectClass(EMageClass NewClass);

	/** Server only. Replaces the abilities with those of the class */
	void SetMageClass(EMageClass NewClass);

	UPROPERTY(Replicated)
	EMageClass MageClass = EMageClass::Fire;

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
