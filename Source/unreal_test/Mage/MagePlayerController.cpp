#include "MagePlayerController.h"

AMagePlayerController::AMagePlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
}

void AMagePlayerController::ZoomCamera(float Steps)
{
	CameraDistance = FMath::Clamp(CameraDistance - Steps * CameraZoomStep, MinCameraDistance, MaxCameraDistance);
}

void AMagePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		// By default the cursor disappears while a mouse button is held
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
}
