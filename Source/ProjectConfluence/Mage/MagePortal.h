#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MagePortal.generated.h"

class AMageCharacter;
class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Takes the players that walk into it to another portal. Each player travels on their own */
UCLASS()
class AMagePortal : public AActor
{
	GENERATED_BODY()

public:

	AMagePortal();

	/** Usually points back here */
	UPROPERTY(EditInstanceOnly, Category="Mage")
	TObjectPtr<AMagePortal> Destination;

	UPROPERTY(EditInstanceOnly, Category="Mage")
	FText Label;

	/** Restores all the health of whoever comes out here. For the portals of the city */
	UPROPERTY(EditInstanceOnly, Category="Mage")
	bool bHealsOnArrival = false;

	/** Where players come out: in front of the portal, far enough not to enter it again */
	FTransform GetExit(const AMageCharacter* Player) const;

protected:

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	FLinearColor Color = FLinearColor(0.35f, 0.1f, 1.0f);

	/** On arrival, since there may be enemies waiting */
	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float InvulnerableTime = 2.0f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UBoxComponent> Trigger;

	/** Two pillars and a lintel */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Frame;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Surface;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UTextRenderComponent> Text;

private:

	void Teleport(TWeakObjectPtr<AMageCharacter> Player);
};
