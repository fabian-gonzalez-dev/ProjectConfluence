#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

/** Placeholder look made of engine shapes, until there is real art */
namespace MageVisuals
{
	/** Constructor only. ShapePath e.g. "/Engine/BasicShapes/Sphere" */
	void SetShape(UStaticMeshComponent* Mesh, const TCHAR* ShapePath);

	void SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color);
}
