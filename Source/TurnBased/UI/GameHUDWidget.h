#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Combat/CombatTypes.h"
#include "GameHUDWidget.generated.h"

class UBorder;
class UButton;
class UCombatSubsystem;
class UHorizontalBox;
class UProgressBar;
class USizeBox;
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
	void UpdateTimingBar(const UCombatSubsystem& Combat);
	void UpdateDamageNumbers(float DeltaTime);

	UFUNCTION() void HandleHit(AActor* Target, int32 Damage, bool bTimed);

	UFUNCTION() void HandleLog(const FString& Message);
	UFUNCTION() void HandleStateChanged(ECombatState NewState);
	UFUNCTION() void OnAttackClicked();
	UFUNCTION() void OnPowerClicked();
	UFUNCTION() void OnDefendClicked();
	UFUNCTION() void OnFleeClicked();

	UPROPERTY() TObjectPtr<UTextBlock> StatusText;
	UPROPERTY() TObjectPtr<UTextBlock> HelpText;
	UPROPERTY() TObjectPtr<UTextBlock> SkillsText;
	UPROPERTY() TObjectPtr<UTextBlock> PowerButtonText;
	UPROPERTY() TObjectPtr<UBorder> CombatPanel;
	UPROPERTY() TObjectPtr<UTextBlock> EnemyText;
	UPROPERTY() TObjectPtr<UTextBlock> TurnText;
	UPROPERTY() TObjectPtr<UTextBlock> LogText;
	UPROPERTY() TObjectPtr<UHorizontalBox> ActionBar;
	UPROPERTY() TObjectPtr<UTextBlock> TimingText;
	UPROPERTY() TObjectPtr<UProgressBar> TimingBar;
	UPROPERTY() TObjectPtr<USizeBox> TimingRow;
	/** Zone verte en fin de barre : la cible a viser. */
	UPROPERTY() TObjectPtr<USizeBox> TimingZone;

	/** Chiffre de degats qui s'envole au-dessus d'un combattant. */
	struct FDamageNumber
	{
		TWeakObjectPtr<UTextBlock> Text;
		FVector WorldLocation = FVector::ZeroVector;
		float Age = 0.f;
	};
	TArray<FDamageNumber> DamageNumbers;

	TArray<FString> LogLines;
};
