#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MageClasses.h"
#include "MagePlayerController.generated.h"

/** Keeps the cursor visible while playing, since it is used to aim */
UCLASS()
class AMagePlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	AMagePlayerController();

	/** Moves the camera closer (positive) or farther (negative), in mouse wheel steps */
	void ZoomCamera(float Steps);

	/** Chosen camera distance. Kept here so that it survives a respawn */
	float GetCameraDistance() const { return CameraDistance; }

	/** Server only. Chosen class, kept here so that it survives a respawn */
	EMageClass MageClass = EMageClass::Fire;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraDistance = 1100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MinCameraDistance = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MaxCameraDistance = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraZoomStep = 120.0f;
};
