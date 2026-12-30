#include "MagePlayerController.h"
#include "Components/InputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MageCharacter.h"
#include "MageHUD.h"
#include "MageLoot.h"
#include "MagePlayerState.h"
#include "MageSaveGame.h"
#include "MageStation.h"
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
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMagePlayerController::OnEat);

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
	AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (Body && AMageStation::IsNear<AMageCraftingStation>(Body))
	{
		OnPanelKey(EMagePanel::Fusion);
	}
	else if (Body && AMageStation::IsNear<AMageStashStation>(Body))
	{
		OnPanelKey(EMagePanel::Stash);
	}
	else if (Body && AMageStation::IsNear<AMageCookingStation>(Body))
	{
		OnPanelKey(EMagePanel::Cooking);
	}
	else if (Body)
	{
		Body->UseAltar();
	}
}

void AMagePlayerController::OnEat()
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (State && State->GetNextDish() == EMageFood::Count)
	{
		ClientWarn_Implementation(TEXT("You have no cooked food"));
	}
	else if (Body)
	{
		Body->Eat();
	}
}

void AMagePlayerController::OnPanelKey(EMagePanel Panel)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		// The key of the inventory also closes its other tab, and the stations that are used with it
		HUD->TogglePanel(Panel == EMagePanel::Inventory && HUD->IsWindowOpen() ? HUD->GetPanel() : Panel);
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
	if (Progress->bHasPet)
	{
		Progress->bHasPet = false;
		Progress->Pets.AddUnique(EMagePetKind::KingSlime);
		Progress->Pet = EMagePetKind::KingSlime;
	}
	ServerRestoreProgress(Progress->Level, Progress->Experience, Progress->MageClass, Progress->Bag, Progress->Equipment, Progress->Trades, Progress->Food,
		Progress->Pets, Progress->Pet, Progress->Stash);
}

void AMagePlayerController::ServerRestoreProgress_Implementation(int32 Level, int32 Experience, EMageClass SavedClass,
	const TArray<FMageItem>& Bag, const TArray<FMageItem>& Equipment, const TArray<FMageTradeProgress>& Trades, const TArray<int32>& Food,
	const TArray<EMagePetKind>& Pets, EMagePetKind Pet, const TArray<FMageItem>& Stash)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || State->IsRestored())
	{
		return;
	}

	State->Restore(Level, Experience, SavedClass, Bag, Equipment, Trades, Food, Pets, Pet, Stash);
	MageClass = State->GetMageClass();
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->ChooseClass(MageClass);
		Body->RefreshStats(EMageRefill::Full);
	}
}

void AMagePlayerController::SaveProgress()
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!Progress || !State || !State->IsRestored()
		|| (Progress->Level == State->GetMageLevel() && Progress->Experience == State->GetExperience() && Progress->MageClass == State->GetMageClass()
			&& Progress->Bag == State->GetBag() && Progress->Equipment == State->GetEquipment() && Progress->Stash == State->GetStash() && Progress->Trades == State->GetTrades()
			&& Progress->Pets == State->GetPets() && Progress->Pet == State->GetPet() && Progress->Food == State->GetFood()))
	{
		return;
	}

	Progress->Level = State->GetMageLevel();
	Progress->Experience = State->GetExperience();
	Progress->MageClass = State->GetMageClass();
	Progress->Bag = State->GetBag();
	Progress->Equipment = State->GetEquipment();
	Progress->Stash = State->GetStash();
	Progress->Trades = State->GetTrades();
	Progress->Pets = State->GetPets();
	Progress->Pet = State->GetPet();
	Progress->Food = State->GetFood();
	UGameplayStatics::SaveGameToSlot(Progress, GetSaveSlot(), 0);
}

bool AMagePlayerController::CanUseStash() const
{
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	return Body && Body->IsAlive() && AMageStation::IsNear<AMageStashStation>(Body);
}

void AMagePlayerController::ServerSortItems_Implementation(EMageStorage Storage)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (State && (Storage != EMageStorage::Stash || CanUseStash()))
	{
		State->SortItems(Storage);
	}
}

void AMagePlayerController::ServerMoveItem_Implementation(EMageStorage From, int32 FromIndex, const FMageItem& Item, EMageStorage To, int32 ToIndex)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || Item.IsEmpty() || !State->GetStorage(From).IsValidIndex(FromIndex) || !(State->GetStorage(From)[FromIndex] == Item))
	{
		return;
	}

	if ((From == EMageStorage::Stash || To == EMageStorage::Stash) && !CanUseStash())
	{
		return;
	}

	if (!State->MoveItem(From, FromIndex, To, ToIndex) && ToIndex == INDEX_NONE)
	{
		ClientWarn(To == EMageStorage::Stash ? TEXT("The stash is full") : TEXT("The bag is full"));
	}
}

void AMagePlayerController::ServerChoosePet_Implementation(EMagePetKind Kind)
{
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->ChoosePet(Kind);
	}
}

void AMagePlayerController::ServerDestroyItem_Implementation(int32 BagIndex)
{
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->DestroyItem(BagIndex);
	}
}

bool AMagePlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	// Before anything else, so that clicking on a name does not also cast
	float X, Y;
	if (Params.Key == EKeys::LeftMouseButton && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick)
		&& GetMousePosition(X, Y) && ClickLootAt(FVector2D(X, Y)))
	{
		return true;
	}
	return Super::InputKey(Params);
}

bool AMagePlayerController::ClickLootAt(const FVector2D& Screen)
{
	const AMageHUD* HUD = GetHUD<AMageHUD>();
	AMageLoot* Loot = HUD ? HUD->FindLootAt(Screen) : nullptr;
	if (Loot)
	{
		ServerPickUp(Loot);
	}
	return Loot != nullptr;
}

void AMagePlayerController::ClickLoot()
{
#if !UE_BUILD_SHIPPING
	FVector2D Screen;
	const AMageHUD* HUD = GetHUD<AMageHUD>();
	if (HUD && HUD->FindClosestLootName(Screen))
	{
		ClickLootAt(Screen);
	}
#endif
}

void AMagePlayerController::ServerPickUp_Implementation(AMageLoot* Loot)
{
	// It may have disappeared while the click was on its way
	if (Loot && Loot->GetOwner() == this)
	{
		Loot->PickUp();
	}
}

void AMagePlayerController::ServerFuse_Implementation(int32 MainIndex, bool bMainWorn, const FMageItem& Main, const TArray<int32>& Materials,
	const TArray<FMageItem>& Spent)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (!State || !Body || !Body->IsAlive() || !AMageStation::IsNear<AMageCraftingStation>(Body))
	{
		return;
	}

	const TArray<FMageItem>& From = bMainWorn ? State->GetEquipment() : State->GetBag();
	if (!From.IsValidIndex(MainIndex) || !(From[MainIndex] == Main) || Materials.Num() != Spent.Num())
	{
		return;
	}
	for (int32 Index = 0; Index < Materials.Num(); ++Index)
	{
		if (!State->GetBag().IsValidIndex(Materials[Index]) || !(State->GetBag()[Materials[Index]] == Spent[Index]))
		{
			return;
		}
	}
	if (const TOptional<bool> Worked = State->Fuse(MainIndex, bMainWorn, Materials, FMath::FRand()))
	{
		ClientFused(*Worked, *Worked ? MageItems::GetFused(Main) : Main);
	}
}

void AMagePlayerController::ClientFused_Implementation(bool bWorked, const FMageItem& Main)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(bWorked ? TEXT("Fusion succeeded: ") + MageItems::GetName(Main) : FString(TEXT("The fusion failed")),
			bWorked ? MageItems::GetColor(Main.Rarity) : FLinearColor(1.0f, 0.4f, 0.2f));
	}
}

void AMagePlayerController::ServerCook_Implementation(EMageFood Dish)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (State && Body && Body->IsAlive() && AMageStation::IsNear<AMageCookingStation>(Body))
	{
		State->Cook(Dish);
	}
}

void AMagePlayerController::ClientFoodFound_Implementation(EMageFood Food)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(MageFood::GetName(Food), MageFood::GetColor());
	}
}

void AMagePlayerController::GiveFood(EMageFood Food, int32 Amount)
{
#if !UE_BUILD_SHIPPING
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (HasAuthority() && State && Food < EMageFood::Count && Amount > 0)
	{
		State->AddFood(Food, Amount);
	}
#endif
}

void AMagePlayerController::ClientItemFound_Implementation(const FMageItem& Item)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(FString::Printf(TEXT("%s   (level %d)"), *MageItems::GetName(Item), Item.Level), MageItems::GetColor(Item.Rarity));
	}
}

void AMagePlayerController::ClientPetFound_Implementation(EMagePetKind Kind)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(TEXT("New pet: ") + MagePets::GetName(Kind) + TEXT("! Change its skin in the inventory (I), under Cosmetics"), FLinearColor(0.4f, 1.0f, 0.3f));
	}
}

void AMagePlayerController::ClientWarn_Implementation(const FString& Text)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(Text, FLinearColor(1.0f, 0.4f, 0.2f));
	}
}

void AMagePlayerController::GiveItem(EMageItemSlot Slot, EMageRarity Rarity, int32 Level)
{
#if !UE_BUILD_SHIPPING
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	FMageItem Item;
	Item.Slot = Slot;
	Item.Rarity = Rarity;
	Item.Level = Level;
	Item = MageItems::Validate(Item);
	if (HasAuthority() && State && !Item.IsEmpty())
	{
		State->AddItem(Item);
	}
#endif
}
