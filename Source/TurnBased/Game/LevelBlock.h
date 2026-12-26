#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelBlock.generated.h"

class UStaticMeshComponent;

/**
 * Bloc de decor solide (sol, plateforme, mur). Taille et couleur se reglent
 * dans le panneau Details et sont visibles directement dans l'editeur.
 */
UCLASS()
class TURNBASED_API ALevelBlock : public AActor
{
	GENERATED_BODY()

public:
	ALevelBlock();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Taille du bloc en unites (X = longueur, Y = profondeur, Z = hauteur). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bloc", meta = (ClampMin = "1"))
	FVector Size = FVector(300.f, 400.f, 40.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bloc")
	FLinearColor Color = FLinearColor(0.45f, 0.4f, 0.35f);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;
};
