#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageResources.h"
#include "MageResourceNode.generated.h"

class AMageAnimal;
class AMageCharacter;
class AMagePlayerState;
class UStaticMesh;
class UStaticMeshComponent;

/** When a player will find a node full again */
USTRUCT()
struct FMageHarvest
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AMagePlayerState> Player;

	/** In server time */
	UPROPERTY()
	double ReadyTime = 0.0;
};

/** Something in a hunting zone that gives a raw resource. Each player gathers it separately, so there is no need to compete for it:
 *  it looks empty only to those who have used it. Each kind only adds its looks */
UCLASS(Abstract)
class AMageResourceNode : public AActor
{
	GENERATED_BODY()

public:

	AMageResourceNode();

	UPROPERTY(EditAnywhere, Category="Mage")
	float Reach = 250.0f;

	/** Seconds until the same player can use it again */
	UPROPERTY(EditAnywhere, Category="Mage")
	float RegrowTime = 60.0f;

	/** Of what it gives. Set by the hunting zone */
	UPROPERTY(Replicated)
	int32 Tier = 1;

	EMageResource GetResource() const { return Resource; }
	EMageTrade GetTrade() const { return MageResources::GetTrade(Resource); }
	const FString& GetLabel() const { return Label; }

	/** What the player does here, e.g. "Mining" */
	FString GetAction() const { return MageTrades::GetName(GetTrade()); }

	bool IsInReach(const AActor* Player) const;

	/** Whether there is something for that player */
	bool IsReadyFor(const AMageCharacter* Player) const;

	/** Server only. Puts what it gives in the bag of the player. Roll goes from 0 to 1, for the chance of one more. False if it did not fit */
	bool Gather(const AMageCharacter* Player, float Roll);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Constructor only. The first part is what is left when it is empty */
	UStaticMeshComponent* AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale, const FLinearColor& Color,
		const FRotator& Rotation = FRotator::ZeroRotator);

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	/** Each kind sets both in its constructor */
	FString Label;
	EMageResource Resource = EMageResource::Ore;

	/** It disappears instead of leaving its first part */
	bool bLeavesNothing = false;

private:

	/** As the player of this computer sees it */
	void UpdateLook();

	TArray<FLinearColor> Colors;

	UPROPERTY(Replicated)
	TArray<FMageHarvest> Harvests;
};

UCLASS()
class AMageOreVein : public AMageResourceNode
{
	GENERATED_BODY()

public:

	AMageOreVein();
};

/** Paler than the ones that are only decoration */
UCLASS()
class AMageTree : public AMageResourceNode
{
	GENERATED_BODY()

public:

	AMageTree();
};

UCLASS()
class AMageFiberPlant : public AMageResourceNode
{
	GENERATED_BODY()

public:

	AMageFiberPlant();
};

/** The body of a dead animal, lying on its side. Each player can skin it once, and it disappears after a minute */
UCLASS()
class AMageCarcass : public AMageResourceNode
{
	GENERATED_BODY()

public:

	AMageCarcass();

	/** The one it was. Set before it appears */
	UPROPERTY(Replicated)
	TSubclassOf<AMageAnimal> Animal;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;

private:

	UPROPERTY()
	TObjectPtr<UStaticMesh> LegShape;
};
