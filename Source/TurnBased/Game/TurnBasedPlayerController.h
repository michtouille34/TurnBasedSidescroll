#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Combat/CombatTypes.h"
#include "TurnBasedPlayerController.generated.h"

class UGameHUDWidget;

/** Affiche le HUD et gere la souris / les raccourcis clavier pendant les combats. */
UCLASS()
class TURNBASED_API ATurnBasedPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	UFUNCTION() void HandleCombatStateChanged(ECombatState NewState);

	void Choose(ECombatAction Action);
	void ChooseAttack() { Choose(ECombatAction::Attack); }
	void ChoosePower() { Choose(ECombatAction::PowerStrike); }
	void ChooseDefend() { Choose(ECombatAction::Defend); }
	void ChooseFlee() { Choose(ECombatAction::Flee); }

	UPROPERTY() TObjectPtr<UGameHUDWidget> HUDWidget;
};
