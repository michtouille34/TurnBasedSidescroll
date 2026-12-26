#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Combat/CombatTypes.h"
#include "GameHUDWidget.generated.h"

class UBorder;
class UButton;
class UHorizontalBox;
class UTextBlock;

/**
 * HUD entierement construit en C++ (pas besoin de Widget Blueprint) :
 * - en haut a gauche : PV / energie / niveau du heros ;
 * - en bas : le panneau de combat (ennemi, journal, boutons d'action).
 */
UCLASS()
class TURNBASED_API UGameHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildTree();
	UTextBlock* MakeText(const FString& Text, int32 Size, const FLinearColor& Color = FLinearColor::White);
	UButton* MakeActionButton(const FString& Label);
	void Submit(ECombatAction Action);

	UFUNCTION() void HandleLog(const FString& Message);
	UFUNCTION() void HandleStateChanged(ECombatState NewState);
	UFUNCTION() void OnAttackClicked();
	UFUNCTION() void OnPowerClicked();
	UFUNCTION() void OnDefendClicked();
	UFUNCTION() void OnFleeClicked();

	UPROPERTY() TObjectPtr<UTextBlock> StatusText;
	UPROPERTY() TObjectPtr<UTextBlock> HelpText;
	UPROPERTY() TObjectPtr<UBorder> CombatPanel;
	UPROPERTY() TObjectPtr<UTextBlock> EnemyText;
	UPROPERTY() TObjectPtr<UTextBlock> TurnText;
	UPROPERTY() TObjectPtr<UTextBlock> LogText;
	UPROPERTY() TObjectPtr<UHorizontalBox> ActionBar;

	TArray<FString> LogLines;
};
