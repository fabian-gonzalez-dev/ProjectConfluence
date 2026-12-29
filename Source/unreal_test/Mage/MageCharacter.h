#pragma once

#include "CoreMinimal.h"
#include "MageAbility.h"
#include "MageCharacterBase.h"
#include "MageCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/** The player's mage: WASD to move, mouse to aim, left click for the basic ability right click for the special and wheel to zoom */
UCLASS()
class AMageCharacter : public AMageCharacterBase
{
	GENERATED_BODY()

public:

	AMageCharacter();

	/** Point under the cursor, at the character's height. Only meaningful for the player who controls it */
	FVector GetAimPoint() const;

	bool ActivateSlot(EMageAbilitySlot Slot);

	/** Cooldown left, in seconds. Duration is that of the whole cooldown */
	float GetSlotCooldown(EMageAbilitySlot Slot, float& OutDuration) const;

protected:

	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnDied() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<UMageAbility> BasicAbility;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	TSubclassOf<UMageAbility> SpecialAbility;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UCameraComponent> Camera;

private:

	void CreateInput();
	void OnMove(const FInputActionValue& Value);
	void OnBasic();
	void OnSpecial();
	void OnZoom(const FInputActionValue& Value);
	const FGameplayAbilitySpec* FindSlot(EMageAbilitySlot Slot) const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BasicAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SpecialAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;
};
