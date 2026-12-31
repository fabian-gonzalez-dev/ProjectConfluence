#include "MagePlayerController.h"
#include "Components/InputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MageAltar.h"
#include "MageCharacter.h"
#include "EngineUtils.h"
#include "MageHUD.h"
#include "MageHuntingZone.h"
#include "MageLoot.h"
#include "MagePlayerState.h"
#include "MagePortal.h"
#include "MageResourceNode.h"
#include "MageSaveGame.h"
#include "MageStation.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
	/** Whether what is there is still what the player saw. A stack may have grown meanwhile */
	bool IsSame(const FMageItem& Current, const FMageItem& Seen)
	{
		return Current == Seen || Current.StacksWith(Seen);
	}

	/** Whether someone is close enough to use a station, the altar, a portal or a place to gather */
	bool IsInReachOf(const AActor* Place, const AActor* Player)
	{
		const AMageStation* Station = Cast<AMageStation>(Place);
		const AMageAltar* Altar = Cast<AMageAltar>(Place);
		const AMageResourceNode* Node = Cast<AMageResourceNode>(Place);
		const AMagePortal* Portal = Cast<AMagePortal>(Place);
		return (Portal && Portal->IsInReach(Player)) || (Station && Station->IsInReach(Player)) || (Node && Node->IsInReach(Player)) || (Altar && Altar->IsInReach(Player));
	}
}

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
	if (Progress->MageClass != EMageClass::Fire)
	{
		Progress->Build = Progress->MageClass;
		Progress->MageClass = EMageClass::Fire;
	}
	ServerRestoreProgress(Progress->Level, Progress->Experience, Progress->Build, Progress->Bag, Progress->Equipment, Progress->Trades, Progress->Food,
		Progress->Pets, Progress->Pet, Progress->Stash, Progress->Gold, Progress->PetFilter);
}

void AMagePlayerController::ServerRestoreProgress_Implementation(int32 Level, int32 Experience, const FMageBuild& SavedBuild,
	const TArray<FMageItem>& Bag, const TArray<FMageItem>& Equipment, const TArray<FMageTradeProgress>& Trades, const TArray<int32>& Food,
	const TArray<EMagePetKind>& Pets, EMagePetKind Pet, const TArray<FMageItem>& Stash, int32 Gold, EMageRarity PetFilter)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || State->IsRestored())
	{
		return;
	}

	State->Restore(Level, Experience, SavedBuild, Bag, Equipment, Trades, Food, Pets, Pet, Stash, Gold, PetFilter);
	Build = State->GetBuild();
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		Body->ChooseBuild(Build);
		Body->RefreshStats(EMageRefill::Full);
	}
}

void AMagePlayerController::SaveProgress()
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!Progress || !State || !State->IsRestored()
		|| (Progress->Level == State->GetMageLevel() && Progress->Experience == State->GetExperience() && Progress->Build == State->GetBuild()
			&& Progress->Bag == State->GetBag() && Progress->Equipment == State->GetEquipment() && Progress->Stash == State->GetStash() && Progress->Trades == State->GetTrades()
			&& Progress->Pets == State->GetPets() && Progress->Pet == State->GetPet() && Progress->Food == State->GetFood() && Progress->Gold == State->GetGold()
			&& Progress->PetFilter == State->GetPetFilter()))
	{
		return;
	}

	Progress->Level = State->GetMageLevel();
	Progress->Experience = State->GetExperience();
	Progress->Build = State->GetBuild();
	Progress->Bag = State->GetBag();
	Progress->Equipment = State->GetEquipment();
	Progress->Stash = State->GetStash();
	Progress->Trades = State->GetTrades();
	Progress->Pets = State->GetPets();
	Progress->Pet = State->GetPet();
	Progress->Food = State->GetFood();
	Progress->Gold = State->GetGold();
	Progress->PetFilter = State->GetPetFilter();
	UGameplayStatics::SaveGameToSlot(Progress, GetSaveSlot(), 0);
}

bool AMagePlayerController::CanUseStash() const
{
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	return Body && Body->IsAlive() && AMageStation::IsNear<AMageStashStation>(Body);
}

bool AMagePlayerController::CanUseShop() const
{
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	return Body && Body->IsAlive() && AMageStation::IsNear<AMageShop>(Body);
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
	if (!State || Item.IsEmpty() || !State->GetStorage(From).IsValidIndex(FromIndex) || !IsSame(State->GetStorage(From)[FromIndex], Item))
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

void AMagePlayerController::ServerMoveAllItems_Implementation(bool bToStash)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || !CanUseStash())
	{
		return;
	}

	const EMageStorage From = bToStash ? EMageStorage::Bag : EMageStorage::Stash;
	const EMageStorage To = bToStash ? EMageStorage::Stash : EMageStorage::Bag;
	if (!State->MoveAllItems(From, To))
	{
		ClientWarn(bToStash ? TEXT("The stash is full") : TEXT("The bag is full"));
	}
}

void AMagePlayerController::ServerChoosePet_Implementation(EMagePetKind Kind)
{
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->ChoosePet(Kind);
	}
}

void AMagePlayerController::ServerSetPetFilter_Implementation(EMageRarity Worst)
{
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->SetPetFilter(Worst);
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
		&& GetMousePosition(X, Y) && ClickNameAt(FVector2D(X, Y)))
	{
		return true;
	}
	return Super::InputKey(Params);
}

bool AMagePlayerController::ClickNameAt(const FVector2D& Screen)
{
	const AMageHUD* HUD = GetHUD<AMageHUD>();
	AActor* Actor = HUD ? HUD->FindNamedAt(Screen) : nullptr;
	if (Actor)
	{
		Interact(Actor);
	}
	return Actor != nullptr;
}

void AMagePlayerController::Interact(AActor* Actor)
{
	AMageCharacter* Body = GetPawn<AMageCharacter>();
	AMageHUD* HUD = GetHUD<AMageHUD>();
	if (!Body || !HUD)
	{
		return;
	}

	const AMageStation* Station = Cast<AMageStation>(Actor);
	if (AMageLoot* Loot = Cast<AMageLoot>(Actor))
	{
		// The server checks the distance
		ServerPickUp(Loot);
	}
	else if (!IsInReachOf(Actor, Body))
	{
		WalkTarget = Actor;
		WalkSide = 0;
		WalkClosest = TNumericLimits<double>::Max();
	}
	else if (AMageResourceNode* Node = Cast<AMageResourceNode>(Actor))
	{
		ServerGather(Node);
	}
	else if (AMagePortal* Portal = Cast<AMagePortal>(Actor))
	{
		if (Portal->HasChoice())
		{
			OpenTravel();
		}
		else
		{
			ServerUsePortal(Portal);
		}
	}
	else if (!Station)
	{
		if (HUD->GetPanel() != EMagePanel::Altar)
		{
			HUD->TogglePanel(EMagePanel::Altar);
		}
	}
	else if (HUD->GetPanel() != Station->GetPanel() && !(HUD->IsCrafting() && Station->GetPanel() == EMagePanel::Upgrade))
	{
		// Clicking again does not close it, so that a double click works too
		HUD->TogglePanel(Station->GetPanel());
	}
}

void AMagePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMageCharacter* Body = GetPawn<AMageCharacter>();
	// The keys were already read in this frame, so any movement is the player's own
	if (!Body || !Body->IsAlive() || !Body->GetPendingMovementInputVector().IsNearlyZero())
	{
		WalkTarget.Reset();
	}
	if (WalkTarget.IsValid())
	{
		Walk(Body);
	}
}

void AMagePlayerController::Walk(AMageCharacter* Body)
{
	AActor* Target = WalkTarget.Get();
	if (IsInReachOf(Target, Body))
	{
		WalkTarget.Reset();
		Interact(Target);
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const double Distance = FVector::Dist2D(Target->GetActorLocation(), Body->GetActorLocation());
	if (Distance < WalkClosest - 10.0)
	{
		WalkClosest = Distance;
		WalkClosestTime = Now;
	}
	const FVector Way = FindWay(Body, Target->GetActorLocation());
	if (Way.IsZero() || Now - WalkClosestTime > 4.0)
	{
		WalkTarget.Reset();
		ClientWarn_Implementation(TEXT("Cannot get there"));
		return;
	}
	Body->AddMovementInput(Way);
}

FVector AMagePlayerController::FindWay(const AMageCharacter* Body, const FVector& Goal)
{
	// Raised from the ground, to ignore what can be stepped over
	constexpr float Step = 40.0f;
	float Radius, HalfHeight;
	Body->GetSimpleCollisionCylinder(Radius, HalfHeight);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, FMath::Max(Radius, HalfHeight - Step * 0.5f));
	const FVector Start = Body->GetActorLocation() + FVector(0.0f, 0.0f, Step * 0.5f);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Body);
	// Some of the places to gather are solid
	Params.AddIgnoredActor(WalkTarget.Get());
	const auto IsClear = [&](const FVector& Direction, double Length)
	{
		return !GetWorld()->SweepTestByChannel(Start, Start + Direction * Length, FQuat::Identity, ECC_Pawn, Shape, Params);
	};

	const FVector Straight = (Goal - Body->GetActorLocation()).GetSafeNormal2D();
	const double Distance = FVector::Dist2D(Goal, Body->GetActorLocation());
	const double Ahead = FMath::Min(Distance, 150.0);
	if (IsClear(Straight, Ahead))
	{
		if (IsClear(Straight, Distance))
		{
			WalkSide = 0;
		}
		return Straight;
	}

	// Always by the same side, or it would go back and forth in front of the obstacle
	for (float Angle = 15.0f; Angle < 180.0f; Angle += 15.0f)
	{
		for (const int32 Side : { 1, -1 })
		{
			const FVector Direction = Straight.RotateAngleAxis(Angle * Side, FVector::UpVector);
			if ((WalkSide == 0 || WalkSide == Side) && IsClear(Direction, Ahead))
			{
				WalkSide = Side;
				return Direction;
			}
		}
	}
	return FVector::ZeroVector;
}

void AMagePlayerController::ClickName()
{
#if !UE_BUILD_SHIPPING
	FVector2D Screen;
	const AMageHUD* HUD = GetHUD<AMageHUD>();
	if (HUD && HUD->FindClosestName(Screen))
	{
		ClickNameAt(Screen);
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

void AMagePlayerController::ServerLevelUp_Implementation(int32 Index, bool bWorn, const FMageItem& Main)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (!State || !Body || !Body->IsAlive() || !AMageStation::IsNear<AMageCraftingStation>(Body))
	{
		return;
	}

	const TArray<FMageItem>& From = bWorn ? State->GetEquipment() : State->GetBag();
	if (From.IsValidIndex(Index) && From[Index] == Main && State->LevelUpItem(Index, bWorn))
	{
		ClientLeveledUp(From[Index]);
	}
}

void AMagePlayerController::ClientLeveledUp_Implementation(const FMageItem& Item)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(FString::Printf(TEXT("%s is now level %d"), *MageItems::GetName(Item), Item.Level), MageItems::GetColor(Item.Rarity));
	}
}

void AMagePlayerController::ServerRefine_Implementation(EMageTrade Refining, int32 Tier, bool bAll)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	const AMageCharacter* Body = GetPawn<AMageCharacter>();
	const bool bNear = Body && Body->IsAlive() && (Refining == EMageTrade::Smelting ? AMageStation::IsNear<AMageSmelter>(Body)
		: Refining == EMageTrade::Woodworking ? AMageStation::IsNear<AMageWoodshop>(Body)
		: Refining == EMageTrade::Weaving ? AMageStation::IsNear<AMageLoom>(Body)
		: Refining == EMageTrade::Leatherworking && AMageStation::IsNear<AMageTannery>(Body));
	if (!State || !bNear)
	{
		return;
	}

	int32 Made = 0;
	int32 Failed = 0;
	while (const TOptional<bool> Worked = State->Refine(Refining, Tier, FMath::FRand()))
	{
		++(*Worked ? Made : Failed);
		if (!bAll)
		{
			break;
		}
	}
	if (Made + Failed > 0)
	{
		ClientRefined(Refining, Tier, Made, Failed);
	}
}

void AMagePlayerController::ClientRefined_Implementation(EMageTrade Refining, int32 Tier, int32 Made, int32 Failed)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		const FString Name = MageItems::GetName(FMageItem::MakeStack(MageResources::GetRefined(Refining), Tier, 1));
		HUD->ShowNotice(Made == 0 ? FString::Printf(TEXT("%s: failed"), *Name)
			: Failed == 0 ? FString::Printf(TEXT("%s x%d"), *Name, Made) : FString::Printf(TEXT("%s x%d   (%d failed)"), *Name, Made, Failed),
			Made > 0 ? MageResources::GetColor(MageResources::GetRefined(Refining)) : FLinearColor(1.0f, 0.4f, 0.2f));
	}
}

void AMagePlayerController::ServerGather_Implementation(AMageResourceNode* Node)
{
	if (AMageCharacter* Body = GetPawn<AMageCharacter>())
	{
		// It checks everything else
		Body->StartGathering(Node);
	}
}

void AMagePlayerController::OpenTravel()
{
	AMageHUD* HUD = GetHUD<AMageHUD>();
	if (HUD && HUD->GetPanel() != EMagePanel::Travel)
	{
		HUD->TogglePanel(EMagePanel::Travel);
	}
}

void AMagePlayerController::ServerTravelTo_Implementation(AMageHuntingZone* Zone)
{
	const AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (!State || !Body || !State->CanEnter(Zone))
	{
		return;
	}

	for (const AMagePortal* Portal : TActorRange<AMagePortal>(GetWorld()))
	{
		if (Portal->HasChoice() && Portal->IsInReach(Body))
		{
			Portal->Send(Body, Zone->Entrance);
			return;
		}
	}
}

void AMagePlayerController::ServerUsePortal_Implementation(AMagePortal* Portal)
{
	AMageCharacter* Body = GetPawn<AMageCharacter>();
	if (Portal && Body && Portal->IsInReach(Body))
	{
		Portal->Send(Body, Portal->Destination);
	}
}

void AMagePlayerController::ReadyForTier(int32 Tier)
{
#if !UE_BUILD_SHIPPING
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	const AMageHuntingZone* Zone = AMageHuntingZone::Find(GetWorld(), Tier);
	if (!HasAuthority() || !State || !Zone)
	{
		return;
	}

	while (State->GetMageLevel() < Zone->GetRequiredLevel())
	{
		State->AddExperience(AMagePlayerState::GetExperienceToNextLevel(State->GetMageLevel()), Zone->GetRequiredLevel());
	}
	for (int32 Index = 0; Index < MageItems::SlotCount && Tier > 1; ++Index)
	{
		FMageItem Item;
		Item.Slot = static_cast<EMageItemSlot>(Index);
		Item.Rarity = EMageRarity::Legendary;
		Item.Level = 1;
		Item.Tier = Tier - 1;
		const FMageItem& Worn = State->GetEquipment()[Index];
		if (Worn.IsPiece() && (Worn.Tier >= Tier || (Worn.Tier == Item.Tier && Worn.Rarity == Item.Rarity)))
		{
			continue;
		}
		// What was worn goes to the bag, in the space of the new one
		const int32 Space = State->GetBag().IndexOfByPredicate([](const FMageItem& Each) { return Each.IsEmpty(); });
		if (Space == INDEX_NONE || !State->AddItem(Item) || !State->MoveItem(EMageStorage::Bag, Space, EMageStorage::Equipment, Index))
		{
			ClientWarn(TEXT("The bag is full"));
			return;
		}
	}
#endif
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

void AMagePlayerController::ServerBuy_Implementation(EMageFood Dish)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (State && CanUseShop() && State->Buy(Dish))
	{
		ClientFoodFound(Dish);
	}
}

void AMagePlayerController::ServerSell_Implementation(int32 BagIndex, const FMageItem& Item)
{
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (!State || !CanUseShop() || !State->GetBag().IsValidIndex(BagIndex) || !(State->GetBag()[BagIndex] == Item))
	{
		return;
	}

	if (const int32 Price = State->Sell(BagIndex))
	{
		ClientSold(Item, Price);
	}
}

void AMagePlayerController::ClientSold_Implementation(const FMageItem& Item, int32 Price)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		const FString Name = MageItems::GetName(Item) + (Item.IsStack() ? FString::Printf(TEXT(" x%d"), Item.Amount) : FString());
		HUD->ShowNotice(FString::Printf(TEXT("Sold %s: +%d gold"), *Name, Price), FLinearColor(1.0f, 0.75f, 0.2f));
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

void AMagePlayerController::GiveGold(int32 Amount)
{
#if !UE_BUILD_SHIPPING
	if (AMagePlayerState* State = GetPlayerState<AMagePlayerState>())
	{
		State->AddGold(Amount);
	}
#endif
}

void AMagePlayerController::ClientItemFound_Implementation(const FMageItem& Item)
{
	if (AMageHUD* HUD = GetHUD<AMageHUD>())
	{
		HUD->ShowNotice(Item.IsStack() ? FString::Printf(TEXT("%s x%d"), *MageItems::GetName(Item), Item.Amount)
			: FString::Printf(TEXT("%s   (T%d, level %d)"), *MageItems::GetName(Item), Item.Tier, Item.Level),
			Item.IsStack() ? MageResources::GetColor(Item.Resource) : MageItems::GetColor(Item.Rarity));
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

void AMagePlayerController::GiveItem(EMageItemSlot Slot, EMageRarity Rarity, int32 Level, int32 Tier)
{
#if !UE_BUILD_SHIPPING
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	FMageItem Item;
	Item.Slot = Slot;
	Item.Rarity = Rarity;
	Item.Level = Level;
	Item.Tier = Tier;
	Item = MageItems::Validate(Item);
	if (HasAuthority() && State && !Item.IsEmpty())
	{
		State->AddItem(Item);
	}
#endif
}

void AMagePlayerController::GiveResource(EMageResource Resource, int32 Amount, int32 Tier)
{
#if !UE_BUILD_SHIPPING
	AMagePlayerState* State = GetPlayerState<AMagePlayerState>();
	if (HasAuthority() && State && Resource < EMageResource::Count && Tier >= 1 && Tier <= MageItems::MaxTier)
	{
		State->AddItem(FMageItem::MakeStack(Resource, Tier, Amount));
	}
#endif
}
