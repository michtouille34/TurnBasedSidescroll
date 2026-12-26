#include "UI/VictoryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroClasses.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/SideScrollerCharacter.h"

TSharedRef<SWidget> UVictoryWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UVictoryWidget::AddLine(UVerticalBox* Column, const FString& Text, int32 Size, const FLinearColor& Color, float BottomPadding)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(Color));

	UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Block);
	LineSlot->SetHorizontalAlignment(HAlign_Center);
	LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, BottomPadding));
}

UButton* UVictoryWidget::MakeButton(const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	Text->SetText(FText::FromString(Label));
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = 22;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	Button->AddChild(Text);
	return Button;
}

void UVictoryWidget::BuildTree()
{
	// Fond sombre plein ecran, contenu centre.
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Column);

	const FLinearColor Gold(1.f, 0.8f, 0.1f);
	const FLinearColor Soft(0.85f, 0.85f, 0.85f);
	AddLine(Column, TEXT("VICTOIRE !"), 64, Gold, 8.f);
	AddLine(Column, TEXT("Niveau terminé"), 26, FLinearColor::White, 36.f);

	const int32 Seconds = GetWorld() ? FMath::FloorToInt(GetWorld()->GetTimeSeconds()) : 0;
	AddLine(Column, FString::Printf(TEXT("Temps : %d:%02d"), Seconds / 60, Seconds % 60), 22, Soft, 8.f);

	if (const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetOwningPlayerPawn()))
	{
		if (Hero->GetCombatant()->HeroClass != EHeroClass::None)
		{
			AddLine(Column, FString::Printf(TEXT("Classe : %s"), HeroClasses::GetName(Hero->GetCombatant()->HeroClass)), 22, Soft, 8.f);
		}
		AddLine(Column, FString::Printf(TEXT("Niveau atteint : %d"), Hero->GetCombatant()->Level), 22, Soft, 8.f);
	}
	if (const UCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UCombatSubsystem>() : nullptr)
	{
		AddLine(Column, FString::Printf(TEXT("Coups parfaits : %d"), Combat->GetPerfectHitCount()), 22, Soft, 8.f);
		AddLine(Column, FString::Printf(TEXT("Parades : %d"), Combat->GetParryCount()), 22, Soft, 8.f);
		AddLine(Column, FString::Printf(TEXT("K.O. : %d"), Combat->GetDefeatCount()), 22, Soft, 36.f);
	}

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Buttons)->SetHorizontalAlignment(HAlign_Center);

	ReplayButton = MakeButton(TEXT("  Rejouer  "));
	ReplayButton->OnClicked.AddDynamic(this, &UVictoryWidget::OnReplayClicked);
	Buttons->AddChildToHorizontalBox(ReplayButton)->SetPadding(FMargin(10.f, 0.f));

	UButton* QuitButton = MakeButton(TEXT("  Quitter  "));
	QuitButton->OnClicked.AddDynamic(this, &UVictoryWidget::OnQuitClicked);
	Buttons->AddChildToHorizontalBox(QuitButton)->SetPadding(FMargin(10.f, 0.f));
}

void UVictoryWidget::FocusReplayButton()
{
	if (ReplayButton)
	{
		ReplayButton->SetKeyboardFocus();
	}
}

void UVictoryWidget::OnReplayClicked()
{
	if (const UWorld* World = GetWorld())
	{
		const FString MapName = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
		UGameplayStatics::OpenLevel(this, FName(*MapName));
	}
}

void UVictoryWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
