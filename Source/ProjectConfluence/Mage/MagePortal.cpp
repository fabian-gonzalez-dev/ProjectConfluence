#include "MagePortal.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "MageCharacter.h"
#include "MageEffects.h"
#include "MagePlayerController.h"
#include "MageVisuals.h"
#include "TimerManager.h"

AMagePortal::AMagePortal()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootComponent);
	Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
	Trigger->InitBoxExtent(FVector(30.0f, 110.0f, 130.0f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	const FVector FrameLocations[] = { FVector(0.0f, -140.0f, 140.0f), FVector(0.0f, 140.0f, 140.0f), FVector(0.0f, 0.0f, 300.0f) };
	const FVector FrameScales[] = { FVector(0.6f, 0.5f, 2.8f), FVector(0.6f, 0.5f, 2.8f), FVector(0.7f, 3.6f, 0.4f) };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(FrameLocations); ++Index)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Frame%d"), Index));
		Piece->SetupAttachment(RootComponent);
		Piece->SetRelativeLocation(FrameLocations[Index]);
		Piece->SetRelativeScale3D(FrameScales[Index]);
		MageVisuals::SetShape(Piece, TEXT("/Engine/BasicShapes/Cube"));
		Frame.Add(Piece);
	}

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(RootComponent);
	Surface->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	Surface->SetRelativeScale3D(FVector(0.1f, 2.3f, 2.8f));
	Surface->SetCastShadow(false);
	MageVisuals::SetShape(Surface, TEXT("/Engine/BasicShapes/Cube"));

	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(100.0f, 0.0f, 150.0f));
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(700.0f);
	Light->SetCastShadows(false);

	// Always towards the camera, which never rotates
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(RootComponent);
	Text->SetUsingAbsoluteRotation(true);
	Text->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, 380.0f), FRotator(50.0f, 180.0f, 0.0f));
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetWorldSize(70.0f);
	// Only for the editor: while playing, the interface shows the name, which can be clicked
	Text->SetHiddenInGame(true);
}

void AMagePortal::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Text->SetText(Label);
}

void AMagePortal::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AMagePortal::OnOverlap);
}

void AMagePortal::BeginPlay()
{
	Super::BeginPlay();

	MageVisuals::SetColor(Surface, Color);
	for (UStaticMeshComponent* Piece : Frame)
	{
		MageVisuals::SetColor(Piece, FLinearColor(0.2f, 0.2f, 0.25f));
	}
}

FTransform AMagePortal::GetExit(const AMageCharacter* Player) const
{
	const FVector Location = GetActorLocation() + GetActorForwardVector() * 250.0f
		+ FVector(0.0f, 0.0f, Player->GetSimpleCollisionHalfHeight() + 5.0f);
	return FTransform(GetActorRotation(), Location);
}

bool AMagePortal::IsInReach(const AActor* Player) const
{
	return FVector::Dist2D(GetActorLocation(), Player->GetActorLocation()) <= Reach;
}

void AMagePortal::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only players travel, so monsters cannot get out of their zone
	AMageCharacter* Player = Cast<AMageCharacter>(OtherActor);
	if (Player && HasChoice())
	{
		// Only on the computer of that player
		if (AMagePlayerController* Controller = Player->GetController<AMagePlayerController>(); Controller && Controller->IsLocalController())
		{
			Controller->OpenTravel();
		}
	}
	else if (HasAuthority() && Player)
	{
		// The overlap happens in the middle of the player's movement, which must finish first
		GetWorldTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(this, &AMagePortal::Teleport, MakeWeakObjectPtr(Player)));
	}
}

void AMagePortal::Teleport(TWeakObjectPtr<AMageCharacter> Player)
{
	if (Player.IsValid())
	{
		Send(Player.Get(), Destination);
	}
}

void AMagePortal::Send(AMageCharacter* Player, const AMagePortal* To) const
{
	if (!Player->IsAlive() || !To)
	{
		return;
	}

	// Moves aside by itself if someone is standing there
	const FTransform Exit = To->GetExit(Player);
	if (Player->TeleportTo(Exit.GetLocation(), Exit.Rotator()))
	{
		MageCombat::ApplyInvulnerability(Player, InvulnerableTime);
		if (To->bHealsOnArrival)
		{
			MageCombat::HealFully(Player);
		}
	}
}
