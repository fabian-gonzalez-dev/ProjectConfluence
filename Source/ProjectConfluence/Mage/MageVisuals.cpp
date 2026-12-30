#include "MageVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

void MageVisuals::SetShape(UStaticMeshComponent* Mesh, const TCHAR* ShapePath)
{
	ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(ShapePath);
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));

	Mesh->SetStaticMesh(Shape.Object);
	Mesh->SetMaterial(0, Material.Object);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void MageVisuals::SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic* Material = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
