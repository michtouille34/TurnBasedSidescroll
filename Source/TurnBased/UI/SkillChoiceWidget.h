#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Combat/CombatTypes.h"
#include "SkillChoiceWidget.generated.h"

class UButton;

DECLARE_DELEGATE_OneParam(FOnSkillChosen, EHeroSkill);

/** Ecran de montee de niveau : choisir une competence parmi trois (clic, touches 1-3 ou manette). */
UCLASS()
class TURNBASED_API USkillChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxChoices = 3;

	/** A appeler avant AddToViewport. */
	void Setup(const TArray<EHeroSkill>& InChoices, int32 HeroLevel);

	/** Donne le focus a la premiere carte (clavier et manette). */
	void FocusFirstCard();

	FOnSkillChosen OnSkillChosen;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void BuildTree();
	void Choose(int32 Index);

	UFUNCTION() void OnCard0Clicked() { Choose(0); }
	UFUNCTION() void OnCard1Clicked() { Choose(1); }
	UFUNCTION() void OnCard2Clicked() { Choose(2); }

	UPROPERTY() TArray<TObjectPtr<UButton>> Cards;

	TArray<EHeroSkill> Choices;
	int32 Level = 1;
	double OpenTime = 0.0;
	bool bChosen = false;
};
