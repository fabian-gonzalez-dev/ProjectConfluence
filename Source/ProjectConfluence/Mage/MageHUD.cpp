#include "MageHUD.h"
#include "AbilitySystemComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Console.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "MageAltar.h"
#include "MageAnimals.h"
#include "MageAttributeSet.h"
#include "MageCharacter.h"
#include "MageEnemy.h"
#include "MageHudWidget.h"
#include "MageLoot.h"
#include "MagePlayerState.h"
#include "MagePortal.h"
#include "MageResourceNode.h"
#include "MageStation.h"
#include "MageTags.h"
#include "Widgets/SViewport.h"

namespace
{
	/** Has its own bar at the top of the screen */
	bool IsBoss(const AMageCharacterBase* Character)
	{
		const AMageEnemy* Enemy = Cast<AMageEnemy>(Character);
		return Enemy && !Enemy->GetBossName().IsEmpty();
	}

	/** Closes the open window with Escape. It is not a normal key binding because the editor takes that key first, to stop playing */
	class FMageCloseKey : public IInputProcessor
	{
	public:

		explicit FMageCloseKey(AMageHUD* InHUD) : HUD(InHUD) {}

		virtual void Tick(const float DeltaTime, FSlateApplication& Slate, TSharedRef<ICursor> Cursor) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication& Slate, const FKeyEvent& Event) override
		{
			// While dragging a piece, Escape only lets go of it
			if (Event.GetKey() != EKeys::Escape || Event.IsRepeat() || !HUD.IsValid() || Slate.IsDragDropping())
			{
				return false;
			}

			// There may be several games in one editor, and the console closes with the same key
			const UGameViewportClient* Viewport = HUD->GetWorld()->GetGameViewport();
			const TSharedPtr<SViewport> Window = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
			if (!Window || !(Window->HasAnyUserFocus() || Window->HasFocusedDescendants())
				|| (Viewport->ViewportConsole && Viewport->ViewportConsole->ConsoleActive()))
			{
				return false;
			}
			return HUD->ClosePanel();
		}

	private:

		TWeakObjectPtr<AMageHUD> HUD;
	};
}

AMageHUD::AMageHUD()
{
	ClearMaterials();
}

void AMageHUD::BeginPlay()
{
	Super::BeginPlay();

	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		SAssignNew(Widget, SMageHud, this);
		Viewport->AddViewportWidgetContent(Widget.ToSharedRef());
		CloseKey = MakeShared<FMageCloseKey>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(CloseKey);
	}
}

void AMageHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && Widget)
	{
		Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
	}
	Widget.Reset();
	if (CloseKey && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(CloseKey);
	}
	CloseKey.Reset();

	Super::EndPlay(EndPlayReason);
}

void AMageHUD::TogglePanel(EMagePanel NewPanel)
{
	const bool bWasCrafting = IsCrafting();
	Panel = Panel == NewPanel ? EMagePanel::None : NewPanel;
	if (!bWasCrafting || !IsCrafting())
	{
		MainIndex = INDEX_NONE;
	}
	bResourcePlaced = false;
	ClearMaterials();
}

bool AMageHUD::ClosePanel()
{
	if (Panel == EMagePanel::None)
	{
		return false;
	}
	TogglePanel(Panel);
	return true;
}

const AMagePlayerState* AMageHUD::GetState() const
{
	const APlayerController* Player = GetOwningPlayerController();
	return Player ? Player->GetPlayerState<AMagePlayerState>() : nullptr;
}

FMageItem AMageHUD::GetMain() const
{
	const AMagePlayerState* State = GetState();
	const TArray<FMageItem>* From = !State ? nullptr : bMainWorn ? &State->GetEquipment() : &State->GetBag();
	return From && From->IsValidIndex(MainIndex) ? (*From)[MainIndex] : FMageItem();
}

bool AMageHUD::IsUpgradeResource(const FMageItem& Stack) const
{
	const FMageItem Main = GetMain();
	return Stack.IsStack() && MageItems::CanLevelUp(Main) && Stack.Resource == MageItems::GetMaterial(Main.Slot) && Stack.Tier == Main.Tier;
}

void AMageHUD::ChoosePiece(int32 Index, bool bWorn)
{
	// The next piece may need another resource
	bResourcePlaced = false;
	MainIndex = Index;
	bMainWorn = bWorn;
	const AMagePlayerState* State = GetState();
	for (int32& Material : Materials)
	{
		if (!State || !State->IsFusionMaterial(MainIndex, bMainWorn, Material))
		{
			Material = INDEX_NONE;
		}
	}
}

void AMageHUD::PlacePiece(int32 Index, bool bWorn)
{
	const AMagePlayerState* State = GetState();
	if (Panel == EMagePanel::Upgrade)
	{
		PlaceForUpgrade(Index, bWorn);
		return;
	}
	const TArray<FMageItem>* From = !State ? nullptr : bWorn ? &State->GetEquipment() : &State->GetBag();
	if (!From || !From->IsValidIndex(Index) || !(*From)[Index].IsPiece())
	{
		return;
	}

	if (Index == MainIndex && bWorn == bMainWorn)
	{
		ChoosePiece(INDEX_NONE, false);
		return;
	}
	const int32 Placed = bWorn ? INDEX_NONE : Materials.Find(Index);
	if (Placed != INDEX_NONE)
	{
		Materials[Placed] = INDEX_NONE;
		return;
	}

	if (!MageItems::CanBeFused(GetMain()))
	{
		ChoosePiece(Index, bWorn);
	}
	else if (bWorn || !State->IsFusionMaterial(MainIndex, bMainWorn, Index))
	{
		ShowNotice(TEXT("It takes pieces of the same kind, rarity and tier, from the bag"), FLinearColor(1.0f, 0.4f, 0.2f));
	}
	else
	{
		// If all are taken there is nowhere to place it
		SetMaterial(Materials.IndexOfByPredicate([this, State](int32 Material) { return !State->IsFusionMaterial(MainIndex, bMainWorn, Material); }), Index);
	}
}

void AMageHUD::PlaceForUpgrade(int32 Index, bool bWorn)
{
	const AMagePlayerState* State = GetState();
	const TArray<FMageItem>* From = !State ? nullptr : bWorn ? &State->GetEquipment() : &State->GetBag();
	if (!From || !From->IsValidIndex(Index) || (*From)[Index].IsEmpty())
	{
		return;
	}

	const FMageItem& Item = (*From)[Index];
	if (Item.IsPiece())
	{
		ChoosePiece(Index == MainIndex && bWorn == bMainWorn ? INDEX_NONE : Index, bWorn);
	}
	else if (IsUpgradeResource(Item))
	{
		bResourcePlaced = !bResourcePlaced;
	}
	else
	{
		const FMageItem Main = GetMain();
		ShowNotice(!Main.IsPiece() ? FString(TEXT("Place first the piece you want to upgrade"))
			: !MageItems::CanLevelUp(Main) ? FString(TEXT("That piece already has the highest level"))
			: FString::Printf(TEXT("That piece takes %s"), *MageItems::GetName(FMageItem::MakeStack(MageItems::GetMaterial(Main.Slot), Main.Tier, 1))),
			FLinearColor(1.0f, 0.4f, 0.2f));
	}
}

void AMageHUD::SetMaterial(int32 Place, int32 BagIndex)
{
	const AMagePlayerState* State = GetState();
	if (!Materials.IsValidIndex(Place) || (BagIndex != INDEX_NONE && (!State || !State->IsFusionMaterial(MainIndex, bMainWorn, BagIndex))))
	{
		return;
	}

	// It may come from another place of the station
	const int32 Before = BagIndex == INDEX_NONE ? INDEX_NONE : Materials.Find(BagIndex);
	if (Before != INDEX_NONE)
	{
		Materials[Before] = INDEX_NONE;
	}
	Materials[Place] = BagIndex;
}

void AMageHUD::ClearMaterials()
{
	Materials.Init(INDEX_NONE, MageItems::FusionMaterials);
}

void AMageHUD::FollowMove(EMageStorage From, int32 FromIndex, EMageStorage To, int32 ToIndex)
{
	const auto Follow = [&](EMageStorage& Storage, int32& Index)
	{
		if (Storage == From && Index == FromIndex)
		{
			Storage = To;
			Index = ToIndex;
		}
		else if (Storage == To && Index == ToIndex)
		{
			Storage = From;
			Index = FromIndex;
		}
	};

	if (MainIndex != INDEX_NONE)
	{
		EMageStorage Storage = bMainWorn ? EMageStorage::Equipment : EMageStorage::Bag;
		Follow(Storage, MainIndex);
		bMainWorn = Storage == EMageStorage::Equipment;
	}
	for (int32& Material : Materials)
	{
		EMageStorage Storage = EMageStorage::Bag;
		Follow(Storage, Material);
		// What is worn is never spent
		Material = Storage == EMageStorage::Bag ? Material : INDEX_NONE;
	}
}

void AMageHUD::FollowSort()
{
	const AMagePlayerState* State = GetState();
	if (!State)
	{
		return;
	}

	const TArray<FMageItem>& Bag = State->GetBag();
	TArray<FMageItem> Sorted = Bag;
	MageItems::Sort(Sorted);
	const auto Follow = [&Bag, &Sorted](int32& Index)
	{
		const int32 NewIndex = Bag.IsValidIndex(Index) && !Bag[Index].IsEmpty() ? Sorted.IndexOfByKey(Bag[Index]) : INDEX_NONE;
		if (NewIndex != INDEX_NONE)
		{
			// Identical pieces cannot all end up in the same space
			Sorted[NewIndex] = FMageItem();
		}
		Index = NewIndex;
	};
	if (!bMainWorn)
	{
		Follow(MainIndex);
	}
	for (int32& Material : Materials)
	{
		Follow(Material);
	}
}

void AMageHUD::DrawHUD()
{
	Super::DrawHUD();

	Names.Reset();
	const AMageCharacter* Player = Cast<AMageCharacter>(GetOwningPawn());

	// Everyone else has a bar above their head
	for (const AMageCharacterBase* Character : TActorRange<AMageCharacterBase>(GetWorld()))
	{
		const UMageAttributeSet* Attributes = Character->GetAttributes();
		if (Character == Player || !Character->IsAlive() || !Attributes || Attributes->GetMaxHealth() <= 0.0f
			|| IsBoss(Character))
		{
			continue;
		}

		const FVector Head = Character->GetActorLocation() + FVector(0.0f, 0.0f, Character->GetSimpleCollisionHalfHeight() + 30.0f);
		const FVector Screen = Project(Head);
		if (Screen.Z > 0.0f)
		{
			const bool bBurning = Character->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Burning);
			const bool bSlowed = Character->GetAbilitySystemComponent()->HasMatchingGameplayTag(MageTags::State_Slowed);
			const FLinearColor Color = !Character->IsHostileTo(Player) ? FLinearColor::Green
				: Character->IsA<AMageAnimal>() ? FLinearColor(0.9f, 0.8f, 0.3f)
				: bBurning ? FLinearColor(1.0f, 0.4f, 0.0f)
				: bSlowed ? FLinearColor(0.1f, 0.4f, 1.0f) : FLinearColor::Red;
			DrawBar(Screen.X - 30.0f, Screen.Y, 60.0f, 6.0f, Attributes->GetHealth() / Attributes->GetMaxHealth(), Color);
		}
	}

	if (!Player)
	{
		return;
	}

	DrawText(TEXT("Testing: keys 1 to 4 change to fire, water, earth or wind"), FLinearColor(0.8f, 0.8f, 0.8f), 20.0f, 16.0f);
	if (MageItems::IsEasyLoot())
	{
		DrawText(TEXT("Testing: better loot, and fusions never fail (Mage.EasyLoot 0 in the console to turn it off)"), FLinearColor(0.8f, 0.8f, 0.8f), 20.0f, 34.0f);
	}

	if (!Player->IsAlive())
	{
		DrawCentered(TEXT("You died"), FLinearColor::Red, 0.4f, 2.0f);
		return;
	}

	DrawBoss(Player);
	DrawNotices();
	DrawLevelUp(Player);
	DrawAltar(Player);
	DrawNames(Player);
	DrawGathering(Player);
	CloseFarStation(Player);
}

void AMageHUD::DrawBoss(const AMageCharacter* Player)
{
	for (const AMageEnemy* Enemy : TActorRange<AMageEnemy>(GetWorld()))
	{
		const UMageAttributeSet* Attributes = Enemy->GetAttributes();
		if (IsBoss(Enemy) && Enemy->IsAlive() && Attributes && Attributes->GetMaxHealth() > 0.0f && Enemy->GetDistanceTo(Player) < 2500.0f)
		{
			DrawCentered(Enemy->GetBossName(), FLinearColor(1.0f, 0.75f, 0.2f), 0.045f, 1.5f);
			DrawBar(Canvas->ClipX * 0.3f, Canvas->ClipY * 0.09f, Canvas->ClipX * 0.4f, 14.0f, Attributes->GetHealth() / Attributes->GetMaxHealth(), FLinearColor(0.75f, 0.02f, 0.02f));
			return;
		}
	}
}

void AMageHUD::DrawCentered(const FString& Text, const FLinearColor& Color, float Y, float Scale, float Center)
{
	float Width, Height;
	GetTextSize(Text, Width, Height, nullptr, Scale);
	DrawText(Text, Color, Canvas->ClipX * Center - Width * 0.5f, Canvas->ClipY * Y, nullptr, Scale);
}

void AMageHUD::ShowNotice(const FString& Text, const FLinearColor& Color)
{
	// Repeating it only keeps it on screen longer
	Notices.RemoveAll([&Text](const FNotice& Notice) { return Notice.Text == Text; });
	Notices.Add({ Text, Color, GetWorld()->GetTimeSeconds() });
}

void AMageHUD::DrawNotices()
{
	const double Now = GetWorld()->GetTimeSeconds();
	Notices.RemoveAll([Now](const FNotice& Notice) { return Now - Notice.Time > 4.0; });
	// In the middle of what the windows leave free
	const float Center = Widget ? 0.5f * (1.0f - Widget->GetCoveredFraction()) : 0.5f;
	for (int32 Index = 0; Index < Notices.Num(); ++Index)
	{
		// On a dark background, to be read over the grass
		const float Y = 0.62f + 0.035f * Index;
		float Width, Height;
		GetTextSize(Notices[Index].Text, Width, Height, nullptr, 1.2f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), Canvas->ClipX * Center - Width * 0.5f - 8.0f, Canvas->ClipY * Y - 3.0f, Width + 16.0f, Height + 6.0f);
		DrawCentered(Notices[Index].Text, Notices[Index].Color, Y, 1.2f, Center);
	}
}

void AMageHUD::DrawNames(const AMageCharacter* Player)
{
	// Yellow when they are close enough to be used
	const auto GetColor = [](bool bInReach) { return bInReach ? FLinearColor::Yellow : FLinearColor(0.8f, 0.8f, 0.8f); };

	// Before the pieces, so that those never push them out of their place
	for (AMageStation* Station : TActorRange<AMageStation>(GetWorld()))
	{
		DrawName(Station, Station->GetLabel(), GetColor(Station->IsInReach(Player)), Station->GetActorLocation());
	}
	for (AMageAltar* Altar : TActorRange<AMageAltar>(GetWorld()))
	{
		DrawName(Altar, TEXT("Altar of the Elements"), GetColor(Altar->IsInReach(Player)), Altar->GetActorLocation());
	}
	for (AMagePortal* Portal : TActorRange<AMagePortal>(GetWorld()))
	{
		if (Portal->GetDistanceTo(Player) < 3000.0f)
		{
			DrawName(Portal, Portal->Label.ToString(), GetColor(Portal->IsInReach(Player)), Portal->GetActorLocation());
		}
	}
	for (AMageResourceNode* Node : TActorRange<AMageResourceNode>(GetWorld()))
	{
		if (Node != Player->GetGathering() && Node->IsReadyFor(Player) && Node->GetDistanceTo(Player) < 3000.0f)
		{
			DrawName(Node, Node->GetLabel(), GetColor(Node->IsInReach(Player)), Node->GetActorLocation());
		}
	}
	for (AMageLoot* Loot : TActorRange<AMageLoot>(GetWorld()))
	{
		if (Loot->IsForLocalPlayer())
		{
			DrawName(Loot, Loot->GetLabel(), Loot->GetColor(), Loot->GetActorLocation());
		}
	}
}

void AMageHUD::DrawGathering(const AMageCharacter* Player)
{
	const AMageResourceNode* Node = Player->GetGathering();
	const FVector Screen = Project(Player->GetActorLocation() + FVector(0.0f, 0.0f, Player->GetSimpleCollisionHalfHeight() + 40.0f));
	if (!Node || Screen.Z <= 0.0f)
	{
		return;
	}

	float Width, Height;
	GetTextSize(Node->GetAction(), Width, Height, nullptr, 1.2f);
	DrawText(Node->GetAction(), FLinearColor::White, Screen.X - Width * 0.5f, Screen.Y - Height - 6.0f, nullptr, 1.2f);
	DrawBar(Screen.X - 60.0f, Screen.Y, 120.0f, 10.0f, Player->GetGatheringProgress(), MageResources::GetColor(Node->GetResource()));
}

void AMageHUD::DrawName(AActor* Actor, const FString& Name, const FLinearColor& Color, const FVector& Location)
{
	const FVector Screen = Project(Location);
	if (Screen.Z <= 0.0f)
	{
		return;
	}

	float Width, Height;
	GetTextSize(Name, Width, Height, nullptr, 1.2f);
	const FVector2D Size(Width + 16.0f, Height + 8.0f);
	FVector2D Corner(Screen.X - Size.X * 0.5f, Screen.Y + 10.0f);

	// Below the others, so that every name can be clicked
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		if (Names[Index].Area.Intersect(FBox2D(Corner, Corner + Size)))
		{
			Corner.Y = Names[Index].Area.Max.Y + 2.0f;
			Index = -1;
		}
	}

	const FBox2D Area(Corner, Corner + Size);
	Names.Add({ Actor, Area });
	FVector2D Mouse(-1.0, -1.0);
	GetOwningPlayerController()->GetMousePosition(Mouse.X, Mouse.Y);
	DrawRect(Area.IsInside(Mouse) ? FLinearColor(0.25f, 0.25f, 0.3f, 0.9f) : FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), Corner.X, Corner.Y, Size.X, Size.Y);
	DrawText(Name, Color, Corner.X + 8.0f, Corner.Y + 4.0f, nullptr, 1.2f);
}

AActor* AMageHUD::FindNamedAt(const FVector2D& Screen) const
{
	const FDrawnName* Name = Names.FindByPredicate([&Screen](const FDrawnName& Each) { return Each.Area.IsInside(Screen); });
	return Name ? Name->Actor.Get() : nullptr;
}

bool AMageHUD::FindClosestName(FVector2D& OutScreen) const
{
	double Closest = TNumericLimits<double>::Max();
	for (const FDrawnName& Name : Names)
	{
		const double Distance = Name.Actor.IsValid() && GetOwningPawn() ? Name.Actor->GetDistanceTo(GetOwningPawn()) : Closest;
		if (Distance < Closest)
		{
			Closest = Distance;
			OutScreen = Name.Area.GetCenter();
		}
	}
	return Closest < TNumericLimits<double>::Max();
}

void AMageHUD::CloseFarStation(const AMageCharacter* Player)
{
	// The ones before are not of a station
	if (Panel < EMagePanel::Upgrade)
	{
		return;
	}
	if (Panel == EMagePanel::Travel)
	{
		for (const AMagePortal* Portal : TActorRange<AMagePortal>(GetWorld()))
		{
			if (Portal->HasChoice() && Portal->IsInReach(Player))
			{
				return;
			}
		}
	}
	const EMagePanel Opened = IsCrafting() ? EMagePanel::Upgrade : Panel;
	for (const AMageStation* Station : TActorRange<AMageStation>(GetWorld()))
	{
		if (Station->GetPanel() == Opened && Station->IsInReach(Player))
		{
			return;
		}
	}
	Panel = EMagePanel::None;
}

void AMageHUD::DrawLevelUp(const AMageCharacter* Player)
{
	const AMagePlayerState* State = Player->GetPlayerState<AMagePlayerState>();
	// The saved level arriving is not a level up
	if (!State || !State->IsRestored())
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (LastLevel > 0 && State->GetMageLevel() > LastLevel)
	{
		LevelUpTime = Now;
	}
	LastLevel = State->GetMageLevel();
	if (Now - LevelUpTime < 2.5)
	{
		DrawCentered(FString::Printf(TEXT("Level %d!"), LastLevel), FLinearColor::Yellow, 0.25f, 2.0f);
	}
}

void AMageHUD::DrawAltar(const AMageCharacter* Player)
{
	const AMageAltar* Altar = AMageAltar::FindNear(Player);
	if (!Altar)
	{
		return;
	}

	float Y = 0.14f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), Canvas->ClipX * 0.5f - 240.0f, Canvas->ClipY * (Y - 0.02f), 480.0f, Canvas->ClipY * 0.22f);
	DrawCentered(TEXT("Combine your elements"), FLinearColor(0.85f, 0.75f, 0.5f), Y, 1.5f);
	if (Player->GetMageClass() >= EMageClass::Ice)
	{
		DrawCentered(TEXT("Your elements are already combined"), FLinearColor::White, Y + 0.05f, 1.2f);
		return;
	}

	for (const FMageCombination& Combination : MageClasses::GetCombinations())
	{
		if (!Combination.Includes(Player->GetMageClass()))
		{
			continue;
		}

		const FString Text = FString::Printf(TEXT("%s + %s = %s"), *MageClasses::GetInfo(Combination.First).Name,
			*MageClasses::GetInfo(Combination.Second).Name, *Combination.Name);
		Y += 0.045f;
		if (!Combination.IsAvailable())
		{
			DrawCentered(Text + TEXT("   (coming soon)"), FLinearColor(0.7f, 0.7f, 0.7f), Y, 1.2f);
		}
		else if (Player->GetMageLevel() < Altar->RequiredLevel)
		{
			DrawCentered(FString::Printf(TEXT("%s   (level %d needed)"), *Text, Altar->RequiredLevel), FLinearColor(1.0f, 0.5f, 0.3f), Y, 1.2f);
		}
		else
		{
			DrawCentered(Text + TEXT("   -   click on the name of the altar"), FLinearColor::Yellow, Y, 1.2f);
		}
	}
}

void AMageHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X - 1.0f, Y - 1.0f, Width + 2.0f, Height + 2.0f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.0f, 1.0f), Height);
}
