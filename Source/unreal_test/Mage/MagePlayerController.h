#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MageClasses.h"
#include "MagePlayerController.generated.h"

class UMageSaveGame;
enum class EMagePanel : uint8;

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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraDistance = 1100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MinCameraDistance = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float MaxCameraDistance = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category="Mage")
	float CameraZoomStep = 120.0f;

private:

	void OnInteract();
	void OnPanelKey(EMagePanel Panel);

	/** Name of the file. It can be changed with -MageSave=Name, e.g. to play as two people on one computer */
	FString GetSaveSlot() const;
	void LoadProgress();

	/** Only writes if something changed */
	void SaveProgress();

	/** The progress travels with each player, so the server trusts what they bring */
	UFUNCTION(Server, Reliable)
	void ServerRestoreProgress(int32 Level, int32 Experience, EMageClass SavedClass);

	UPROPERTY(Transient)
	TObjectPtr<UMageSaveGame> Progress;
};
