#include "MagePlayerController.h"
#include "Components/InputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MageCharacter.h"
#include "MageHUD.h"
#include "MagePlayerState.h"
#include "MageSaveGame.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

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

		LoadProgress();
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AMagePlayerController::SaveProgress, 2.0f, true);
	}
}

void AMagePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SaveProgress();

	Super::EndPlay(EndPlayReason);
}

void AMagePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AMagePlayerController::OnInteract);

	auto BindPanel = [this](const FKey& Key, EMagePanel Panel)
	{
		FInputKeyBinding Binding(FInputChord(Key), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &AMagePlayerController::OnPanelKey, Panel);
		InputComponent->KeyBindings.Add(Binding);
	};
	BindPanel(EKeys::I, EMagePanel::Inventory);
	BindPanel(EKeys::K, EMagePanel::Skills);
	BindPanel(EKeys::C, EMagePanel::Character);
}

void AMagePlayerController::OnInteract()
{
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->UseAltar();
	}
}

void AMagePlayerController::OnPanelKey(EMagePanel Panel)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->TogglePanel(Panel);
	}
}

FString AMagePlayerController::GetSaveSlot() const
{
	FString Slot = TEXT("MageProgress");
	FParse::Value(FCommandLine::Get(), TEXT("MageSave="), Slot);

	// Several players tested in one editor would otherwise overwrite each other
	const int32 EditorPlayer = GetWorld()->GetOutermost()->GetPIEInstanceID();
	return EditorPlayer > 0 ? FString::Printf(TEXT("%s_%d"), *Slot, EditorPlayer) : Slot;
}

void AMagePlayerController::LoadProgress()
{
	Progress = Cast<UMageSaveGame>(UGameplayStatics::LoadGameFromSlot(GetSaveSlot(), 0));
	if (!Progress)
	{
		Progress = NewObject<UMageSaveGame>(this);
	}
	ServerRestoreProgress(Progress->Level, Progress->Experience, Progress->MageClass);
}

void AMagePlayerController::ServerRestoreProgress_Implementation(int32 Level, int32 Experience, EMageClass SavedClass)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || State->IsRestored())
	{
		return;
	}

	State->Restore(Level, Experience, SavedClass);
	MageClass = State->GetMageClass();
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->ChooseClass(MageClass);
		Body->RefreshStats(true);
	}
}

void AMagePlayerController::SaveProgress()
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!Progress || !State || !State->IsRestored()
		|| (Progress->Level == State->GetMageLevel() && Progress->Experience == State->GetExperience() && Progress->MageClass == State->GetMageClass()))
	{
		return;
	}

	Progress->Level = State->GetMageLevel();
	Progress->Experience = State->GetExperience();
	Progress->MageClass = State->GetMageClass();
	UGameplayStatics::SaveGameToSlot(Progress, GetSaveSlot(), 0);
}
