#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatFeedbackComponent.generated.h"

class UStaticMeshComponent;

/**
 * Effets visuels d'un combattant : elan puis charge quand il frappe,
 * flash rouge et tremblement quand il est touche.
 * Seuls les meshes bougent : la position de l'acteur ne change pas.
 */
UCLASS(ClassGroup = (Combat))
class TURNBASED_API UCombatFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatFeedbackComponent();

	/** A appeler une fois dans BeginPlay. Accessory suit les mouvements mais ne change pas de couleur. */
	void Setup(UStaticMeshComponent* InBody, const FLinearColor& InBodyColor, UStaticMeshComponent* InAccessory);

	/** Joue l'effet "touche". Strength = 1 pour un coup normal. */
	void PlayHit(float Strength);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateLunge(float DeltaTime);

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Accessory;

	FLinearColor BodyColor = FLinearColor::White;
	FVector BodyBaseLocation = FVector::ZeroVector;
	FVector AccessoryBaseLocation = FVector::ZeroVector;

	float LungeOffset = 0.f;
	float ShakeStrength = 0.f;
	float FlashTimeLeft = 0.f;
};
