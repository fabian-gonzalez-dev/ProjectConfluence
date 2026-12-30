#include "MageSlime.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MageCharacter.h"
#include "MageVisuals.h"

AMageSlime::AMageSlime()
{
	InitialHealth = 60.0f;
	InitialMoveSpeed = 220.0f;
	Color = FLinearColor(0.1f, 0.7f, 0.15f);

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 45.0f);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	Body->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.7f));
	MageVisuals::SetShape(Body, TEXT("/Engine/BasicShapes/Sphere"));
}

void AMageSlime::UpdateBehavior(AMageCharacter* Target)
{
	AddMovementInput((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D());
	TryContactAttack(Target);
}
