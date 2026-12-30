#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "MageStation.generated.h"

class UStaticMeshComponent;
enum class EMagePanel : uint8;

/** Place in the city that is used from its own window. Each kind only adds its looks */
UCLASS(Abstract)
class AMageStation : public AActor
{
	GENERATED_BODY()

public:

	AMageStation();

	UPROPERTY(EditAnywhere, Category="Mage")
	float Reach = 300.0f;

	const FString& GetLabel() const { return Label; }

	/** The window it is used from */
	EMagePanel GetPanel() const { return Panel; }

	bool IsInReach(const AActor* Player) const;

	/** Whether someone is close enough to a station of this kind to use it */
	template<typename T>
	static bool IsNear(const AActor* Player)
	{
		for (const T* Station : TActorRange<T>(Player->GetWorld()))
		{
			if (Station->IsInReach(Player))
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

	/** Each kind sets both in its constructor */
	FString Label;
	EMagePanel Panel{};

private:

	TArray<FLinearColor> Colors;
};

/** Where equipment goes up a level, or is fused into a better rarity. An anvil next to a small furnace */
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

/** Where ore becomes ingots. A furnace with a chimney */
UCLASS()
class AMageSmelter : public AMageStation
{
	GENERATED_BODY()

public:

	AMageSmelter();
};

/** Where wood becomes planks. A log on a saw bench */
UCLASS()
class AMageWoodshop : public AMageStation
{
	GENERATED_BODY()

public:

	AMageWoodshop();
};

/** Where fiber becomes cloth. A loom */
UCLASS()
class AMageLoom : public AMageStation
{
	GENERATED_BODY()

public:

	AMageLoom();
};

/** Where hides become leather. A hide stretched on a frame */
UCLASS()
class AMageTannery : public AMageStation
{
	GENERATED_BODY()

public:

	AMageTannery();
};

/** Where dishes are bought, and pieces and resources are sold. A market stall with an awning */
UCLASS()
class AMageShop : public AMageStation
{
	GENERATED_BODY()

public:

	AMageShop();
};

/** Where ingredients become dishes. A pot over a fire, with a table */
UCLASS()
class AMageCookingStation : public AMageStation
{
	GENERATED_BODY()

public:

	AMageCookingStation();
};
