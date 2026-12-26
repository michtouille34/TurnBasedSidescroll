#include "Game/TBVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void TBVisuals::SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return;
	}

	static TWeakObjectPtr<UMaterialInterface> CachedBase;
	if (!CachedBase.IsValid())
	{
		CachedBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (UMaterialInterface* Base = CachedBase.Get())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Mesh);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Mesh->SetMaterial(0, MID);
	}
}
