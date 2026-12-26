#include "UI/CardChoiceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Widgets/SViewport.h"

namespace
{
	/** Le joueur martele peut-etre encore Espace en fin de combat : on ignore les choix trop rapides. */
	constexpr double InputDelay = 0.6;

	constexpr float CardWidth = 320.f;
	constexpr float CardHeight = 230.f;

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

void UCardChoiceWidget::Setup(const FString& InTitle, const FString& InSubtitle, const TArray<FChoiceCard>& InCards)
{
	Title = InTitle;
	Subtitle = InSubtitle;
	Cards = InCards;
	OpenTime = FPlatformTime::Seconds();
}

TSharedRef<SWidget> UCardChoiceWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UCardChoiceWidget::BuildTree()
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Column);

	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(
		MakeText(WidgetTree, Title, 52, FLinearColor(1.f, 0.8f, 0.1f)));
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	UVerticalBoxSlot* SubtitleSlot = Column->AddChildToVerticalBox(
		MakeText(WidgetTree, Subtitle, 20, FLinearColor::White));
	SubtitleSlot->SetHorizontalAlignment(HAlign_Center);
	SubtitleSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 32.f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Row)->SetHorizontalAlignment(HAlign_Center);

	for (int32 Index = 0; Index < FMath::Min(Cards.Num(), MaxCards); ++Index)
	{
		const FChoiceCard& Info = Cards[Index];

		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
		Content->AddChildToVerticalBox(MakeText(WidgetTree, FString::Printf(TEXT("%d · %s"), Index + 1, *Info.Name), 22, FLinearColor::Black))
			->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
		// Espaces insecables : pas de "%" ou de ":" seul en debut de ligne.
		const FString Text = Info.Description.Replace(TEXT(" %"), TEXT("\u00A0%")).Replace(TEXT(" :"), TEXT("\u00A0:"));
		UTextBlock* Description = MakeText(WidgetTree, Text, 17, FLinearColor::Black);
		Description->SetWrapTextAt(CardWidth - 40.f);
		Content->AddChildToVerticalBox(Description)->SetHorizontalAlignment(HAlign_Center);

		UButton* Card = WidgetTree->ConstructWidget<UButton>();
		if (UButtonSlot* CardSlot = Cast<UButtonSlot>(Card->AddChild(Content)))
		{
			CardSlot->SetHorizontalAlignment(HAlign_Fill);
			CardSlot->SetVerticalAlignment(VAlign_Center);
			CardSlot->SetPadding(FMargin(14.f));
		}
		CardButtons.Add(Card);

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>();
		CardSize->SetWidthOverride(CardWidth);
		CardSize->SetHeightOverride(CardHeight);
		CardSize->AddChild(Card);
		Row->AddChildToHorizontalBox(CardSize)->SetPadding(FMargin(12.f, 0.f));
	}

	if (CardButtons.IsValidIndex(0)) { CardButtons[0]->OnClicked.AddDynamic(this, &UCardChoiceWidget::OnCard0Clicked); }
	if (CardButtons.IsValidIndex(1)) { CardButtons[1]->OnClicked.AddDynamic(this, &UCardChoiceWidget::OnCard1Clicked); }
	if (CardButtons.IsValidIndex(2)) { CardButtons[2]->OnClicked.AddDynamic(this, &UCardChoiceWidget::OnCard2Clicked); }
}

void UCardChoiceWidget::FocusFirstCard()
{
	if (CardButtons.IsValidIndex(0))
	{
		CardButtons[0]->SetKeyboardFocus();
	}
}

void UCardChoiceWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Au lancement, la fenetre de jeu reprend le focus juste apres l'ouverture de l'ecran.
	const UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	const TSharedPtr<SViewport> ViewportWidget = Viewport ? Viewport->GetGameViewportWidget() : nullptr;
	if (ViewportWidget && ViewportWidget->HasKeyboardFocus())
	{
		FocusFirstCard();
	}
}

FReply UCardChoiceWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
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

FReply UCardChoiceWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Un clic a cote des cartes ne doit pas faire perdre le focus clavier.
	FocusFirstCard();
	return FReply::Handled();
}

void UCardChoiceWidget::Choose(int32 Index)
{
	if (bChosen || !Cards.IsValidIndex(Index) || FPlatformTime::Seconds() - OpenTime < InputDelay)
	{
		return;
	}
	bChosen = true;
	OnCardChosen.ExecuteIfBound(Index);
}
