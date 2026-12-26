#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VictoryWidget.generated.h"

class UButton;
class UVerticalBox;

/** Ecran de fin de niveau : statistiques, rejouer, quitter. */
UCLASS()
class TURNBASED_API UVictoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Donne le focus au bouton Rejouer (clavier et manette). */
	void FocusReplayButton();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildTree();
	void AddLine(UVerticalBox* Column, const FString& Text, int32 Size, const FLinearColor& Color, float BottomPadding);
	UButton* MakeButton(const FString& Label);

	UFUNCTION() void OnReplayClicked();
	UFUNCTION() void OnQuitClicked();

	UPROPERTY() TObjectPtr<UButton> ReplayButton;
};
