#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Combat/CombatTypes.h"
#include "TurnBasedPlayerController.generated.h"

class UCardChoiceWidget;
class UCombatantComponent;
class UGameHUDWidget;
class UVictoryWidget;
struct FChoiceCard;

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
	UFUNCTION() void HandleLevelCompleted();

	/** Debut de partie : choisir sa classe. */
	UFUNCTION() void ShowClassChoice();

	/** Apres un combat : propose les competences puis les objets en attente, un ecran a la fois. */
	UFUNCTION() void ShowNextReward();

	/** Renvoient faux s'il n'y a plus rien a proposer. */
	bool ShowSkillChoice();
	bool ShowItemChoice();

	/** Met le jeu en pause et affiche des cartes (faux s'il n'y en a aucune). OnChosen recoit l'index choisi, une fois l'ecran ferme et le jeu repris. */
	bool ShowCards(const FString& Title, const FString& Subtitle, const TArray<FChoiceCard>& Cards, TFunction<void(int32)> OnChosen);
	void CloseCards();

	UCombatantComponent* GetHeroCombatant() const;

	void Choose(ECombatAction Action);
	void ChooseAttack() { Choose(ECombatAction::Attack); }
	void ChoosePower() { Choose(ECombatAction::PowerStrike); }
	void ChooseDefend() { Choose(ECombatAction::Defend); }
	void ChooseFlee() { Choose(ECombatAction::Flee); }

	UPROPERTY() TObjectPtr<UGameHUDWidget> HUDWidget;
	UPROPERTY() TObjectPtr<UVictoryWidget> VictoryWidget;
	UPROPERTY() TObjectPtr<UCardChoiceWidget> CardWidget;
};
