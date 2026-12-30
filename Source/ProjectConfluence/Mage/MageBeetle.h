#pragma once

#include "CoreMinimal.h"
#include "MageEnemy.h"
#include "MageBeetle.generated.h"

UENUM()
enum class EMageBeetlePhase : uint8
{
	Walk,
	/** Warns before charging. The direction is already decided */
	Aim,
	Charge,
	Rest
};

/** Tough monster that charges in a straight line and knocks back whoever it hits */
UCLASS()
class AMageBeetle : public AMageEnemy
{
	GENERATED_BODY()

public:

	AMageBeetle();

	EMageBeetlePhase GetPhase() const { return Phase; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	virtual void UpdateBehavior(AMageCharacter* Target) override;
	virtual void OnTargetLost() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ChargeRange = 700.0f;

	/** Over its walking speed, so slows and roots also affect the charge */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ChargeSpeedFactor = 7.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float AimTime = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float ChargeTime = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float RestTime = 1.5f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Horn;

private:

	void SetPhase(EMageBeetlePhase NewPhase, float Duration);

	/** Color shows the phase */
	UFUNCTION()
	void OnRep_Phase();

	UPROPERTY(ReplicatedUsing=OnRep_Phase)
	EMageBeetlePhase Phase = EMageBeetlePhase::Walk;

	double PhaseStart = 0.0;
	double PhaseEnd = 0.0;
	FVector ChargeDirection = FVector::ForwardVector;
};
