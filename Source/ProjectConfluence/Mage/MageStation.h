#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "MageStation.generated.h"

class UStaticMeshComponent;

/** Place in the city that is used from its own window. Each kind only adds its looks */
UCLASS(Abstract)
class AMageStation : public AActor
{
	GENERATED_BODY()

public:

	AMageStation();

	UPROPERTY(EditAnywhere, Category="Mage")
	float Reach = 300.0f;

	/** Whether someone is close enough to a station of this kind to use it */
	template<typename T>
	static bool IsNear(const AActor* Player)
	{
		for (const T* Station : TActorRange<T>(Player->GetWorld()))
		{
			if (FVector::Dist2D(Station->GetActorLocation(), Player->GetActorLocation()) <= Station->Reach)
			{
				return true;
			}
		}
		return false;
	}

protected:

	virtual void BeginPlay() override;

	/** Constructor only */
	void AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& Scale, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category="Mage")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

private:

	TArray<FLinearColor> Colors;
};

/** Where equipment is fused into a better rarity. An anvil next to a small furnace */
UCLASS()
class AMageCraftingStation : public AMageStation
{
	GENERATED_BODY()

public:

	AMageCraftingStation();
};

/** Where each player keeps the pieces they do not carry. A chest */
UCLASS()
class AMageStashStation : public AMageStation
{
	GENERATED_BODY()

public:

	AMageStashStation();
};

/** Where ingredients become dishes. A pot over a fire, with a table */
UCLASS()
class AMageCookingStation : public AMageStation
{
	GENERATED_BODY()

public:

	AMageCookingStation();
};
