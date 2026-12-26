#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CardChoiceWidget.generated.h"

class UButton;

DECLARE_DELEGATE_OneParam(FOnCardChosen, int32 /*Index*/);

struct FChoiceCard
{
	FString Name;
	FString Description;
};

/** Ecran plein cadre : choisir une carte parmi trois au plus (clic, touches 1-3 ou manette). */
UCLASS()
class TURNBASED_API UCardChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxCards = 3;

	/** A appeler avant AddToViewport. */
	void Setup(const FString& InTitle, const FString& InSubtitle, const TArray<FChoiceCard>& InCards);

	/** Donne le focus a la premiere carte (clavier et manette). */
	void FocusFirstCard();

	FOnCardChosen OnCardChosen;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void BuildTree();
	void Choose(int32 Index);

	UFUNCTION() void OnCard0Clicked() { Choose(0); }
	UFUNCTION() void OnCard1Clicked() { Choose(1); }
	UFUNCTION() void OnCard2Clicked() { Choose(2); }

	UPROPERTY() TArray<TObjectPtr<UButton>> CardButtons;

	FString Title;
	FString Subtitle;
	TArray<FChoiceCard> Cards;
	double OpenTime = 0.0;
	bool bChosen = false;
};
