#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageFood.h"
#include "MageItems.h"
#include "MageLoot.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** A piece or an ingredient on the ground. It belongs to one player: nobody else sees it, so there is no need to compete for it */
UCLASS()
class AMageLoot : public AActor
{
	GENERATED_BODY()

public:

	AMageLoot();

	/** Server only */
	static AMageLoot* Drop(APlayerController* Player, const FMageItem& Item, const FVector& Location);
	static AMageLoot* Drop(APlayerController* Player, EMageFood Food, const FVector& Location);

	const FMageItem& GetItem() const { return Item; }
	bool IsFood() const { return Food != EMageFood::Count; }
	FString GetLabel() const;
	FLinearColor GetColor() const;

	/** The host has the pieces of everyone in its world, but must only see its own */
	bool IsForLocalPlayer() const;

	/** Server only. Its owner clicked on it */
	void PickUp();

	/** Server only. Puts it in the bag of its owner. False if it is full */
	bool Collect();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float PickupRange = 600.0f;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Column that makes it easy to find */
	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TObjectPtr<UPointLightComponent> Light;

private:

	static AMageLoot* Drop(APlayerController* Player, const FMageItem& Item, EMageFood Food, const FVector& Location);

	UPROPERTY(Replicated)
	FMageItem Item;

	/** Count if it is a piece of equipment */
	UPROPERTY(Replicated)
	EMageFood Food = EMageFood::Count;
};
