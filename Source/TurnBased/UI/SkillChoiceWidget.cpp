#include "UI/SkillChoiceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/HeroSkills.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

namespace
{
	/** Le joueur martele peut-etre encore Espace en fin de combat : on ignore les choix trop rapides. */
	constexpr double InputDelay = 0.6;

	constexpr float CardWidth = 320.f;

	UTextBlock* MakeText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		Block->SetText(FText::FromString(Text));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = Size;
		Block->SetFont(Font);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}
}

void USkillChoiceWidget::Setup(const TArray<EHeroSkill>& InChoices, int32 HeroLevel)
{
	Choices = InChoices;
	Level = HeroLevel;
	OpenTime = FPlatformTime::Seconds();
}

TSharedRef<SWidget> USkillChoiceWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void USkillChoiceWidget::BuildTree()
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Column);

	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(
		MakeText(WidgetTree, FString::Printf(TEXT("NIVEAU %d !"), Level), 52, FLinearColor(1.f, 0.8f, 0.1f)));
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	UVerticalBoxSlot* SubtitleSlot = Column->AddChildToVerticalBox(
		MakeText(WidgetTree, TEXT("Choisis une compétence (clic ou touches 1 à 3)"), 20, FLinearColor::White));
	SubtitleSlot->SetHorizontalAlignment(HAlign_Center);
	SubtitleSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 32.f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Row)->SetHorizontalAlignment(HAlign_Center);

	for (int32 Index = 0; Index < FMath::Min(Choices.Num(), MaxChoices); ++Index)
	{
		const HeroSkills::FInfo& Info = HeroSkills::Get(Choices[Index]);

		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
		Content->AddChildToVerticalBox(MakeText(WidgetTree, FString::Printf(TEXT("%d · %s"), Index + 1, Info.Name), 22, FLinearColor::Black))
			->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
		UTextBlock* Description = MakeText(WidgetTree, Info.Description, 17, FLinearColor::Black);
		Description->SetWrapTextAt(CardWidth - 40.f);
		Content->AddChildToVerticalBox(Description)->SetHorizontalAlignment(HAlign_Center);

		UButton* Card = WidgetTree->ConstructWidget<UButton>();
		if (UButtonSlot* CardSlot = Cast<UButtonSlot>(Card->AddChild(Content)))
		{
			CardSlot->SetHorizontalAlignment(HAlign_Fill);
			CardSlot->SetVerticalAlignment(VAlign_Center);
			CardSlot->SetPadding(FMargin(14.f));
		}
		Cards.Add(Card);

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>();
		CardSize->SetWidthOverride(CardWidth);
		CardSize->SetHeightOverride(200.f);
		CardSize->AddChild(Card);
		Row->AddChildToHorizontalBox(CardSize)->SetPadding(FMargin(12.f, 0.f));
	}

	if (Cards.IsValidIndex(0)) { Cards[0]->OnClicked.AddDynamic(this, &USkillChoiceWidget::OnCard0Clicked); }
	if (Cards.IsValidIndex(1)) { Cards[1]->OnClicked.AddDynamic(this, &USkillChoiceWidget::OnCard1Clicked); }
	if (Cards.IsValidIndex(2)) { Cards[2]->OnClicked.AddDynamic(this, &USkillChoiceWidget::OnCard2Clicked); }
}

void USkillChoiceWidget::FocusFirstCard()
{
	if (Cards.IsValidIndex(0))
	{
		Cards[0]->SetKeyboardFocus();
	}
}

FReply USkillChoiceWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Rangee du haut (QWERTY et AZERTY) et pave numerique.
	const FKey Key = InKeyEvent.GetKey();
	int32 Index = INDEX_NONE;
	if (Key == EKeys::One || Key == EKeys::NumPadOne || Key == EKeys::Ampersand) { Index = 0; }
	else if (Key == EKeys::Two || Key == EKeys::NumPadTwo || Key == EKeys::E_AccentAigu) { Index = 1; }
	else if (Key == EKeys::Three || Key == EKeys::NumPadThree || Key == EKeys::Quote) { Index = 2; }

	if (Index != INDEX_NONE)
	{
		Choose(Index);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USkillChoiceWidget::Choose(int32 Index)
{
	if (bChosen || !Choices.IsValidIndex(Index) || FPlatformTime::Seconds() - OpenTime < InputDelay)
	{
		return;
	}
	bChosen = true;
	OnSkillChosen.ExecuteIfBound(Choices[Index]);
}
