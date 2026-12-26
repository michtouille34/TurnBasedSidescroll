#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

/** Petits utilitaires pour les visuels "prototype" (cubes colores). */
namespace TBVisuals
{
	/** Chemin du cube de base du moteur. */
	inline const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	/** Applique une couleur unie au mesh via un materiau dynamique. */
	TURNBASED_API void SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color);
}
