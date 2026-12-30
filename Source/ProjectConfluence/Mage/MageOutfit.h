#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MageItems.h"
#include "MageOutfit.generated.h"

class UMaterialInterface;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMesh;

/** Shows on a body the pieces it wears, except the accessories. Each kind has its own figure, with details in the color of its rarity */
UCLASS()
class UMageOutfit : public UActorComponent
{
	GENERATED_BODY()

public:

	UMageOutfit();

	/** Indexed by EMageItemSlot. Only what changed is made again, so it can be called every frame */
	void Show(USkeletalMeshComponent* Body, const TArray<FMageItem>& Equipment);

	/** Parts that the figure of a slot has now. Zero if nothing is shown in it */
	int32 CountParts(EMageItemSlot Slot) const;

private:

	void AddFigure(USkeletalMeshComponent* Body, const FMageItem& Item);

	/** Indexed by the shapes of the parts */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Shapes;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Material;

	/** Of every slot together. Each one has the name of its slot as a tag */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Parts;

	/** What the parts represent */
	TArray<FMageItem> Shown;
};
