#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

/** Placeholder look made of engine shapes, until there is real art */
namespace MageVisuals
{
	inline const TCHAR* const Cube = TEXT("/Engine/BasicShapes/Cube");
	inline const TCHAR* const Sphere = TEXT("/Engine/BasicShapes/Sphere");
	inline const TCHAR* const Cylinder = TEXT("/Engine/BasicShapes/Cylinder");
	inline const TCHAR* const Cone = TEXT("/Engine/BasicShapes/Cone");

	/** Constructor only. ShapePath e.g. "/Engine/BasicShapes/Sphere" */
	void SetShape(UStaticMeshComponent* Mesh, const TCHAR* ShapePath);

	void SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color);
}
