#include "UI/GameHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Player/SideScrollerCharacter.h"

TSharedRef<SWidget> UGameHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

UTextBlock* UGameHUDWidget::MakeText(const FString& Text, int32 Size, const FLinearColor& Color)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(FText::FromString(Text));
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetShadowOffset(FVector2D(1.f, 1.f));
	Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	return Block;
}

UButton* UGameHUDWidget::MakeActionButton(const FString& Label)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	UTextBlock* Text = MakeText(Label, 16, FLinearColor::Black);
	Text->SetShadowOffset(FVector2D::ZeroVector);
	Button->AddChild(Text);
	UHorizontalBoxSlot* BoxSlot = ActionBar->AddChildToHorizontalBox(Button);
	BoxSlot->SetPadding(FMargin(6.f, 0.f));
	return Button;
}

void UGameHUDWidget::BuildTree()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// --- Statut du heros (haut gauche) ---
	StatusText = MakeText(TEXT(""), 20);
	if (UCanvasPanelSlot* StatusSlot = Root->AddChildToCanvas(StatusText))
	{
		StatusSlot->SetAnchors(FAnchors(0.f, 0.f));
		StatusSlot->SetPosition(FVector2D(30.f, 30.f));
		StatusSlot->SetAutoSize(true);
	}

	HelpText = MakeText(TEXT("Q/D ou ←/→ : bouger   Espace : sauter (double saut)   Saute sur un ennemi pour l'attaquer en premier !"), 14, FLinearColor(0.85f, 0.85f, 0.85f));
	if (UCanvasPanelSlot* HelpSlot = Root->AddChildToCanvas(HelpText))
	{
		HelpSlot->SetAnchors(FAnchors(0.f, 0.f));
		HelpSlot->SetPosition(FVector2D(30.f, 62.f));
		HelpSlot->SetAutoSize(true);
	}

	// --- Panneau de combat (bas centre) ---
	CombatPanel = WidgetTree->ConstructWidget<UBorder>();
	CombatPanel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.75f));
	CombatPanel->SetPadding(FMargin(20.f));
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(CombatPanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 1.f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 1.f));
		PanelSlot->SetPosition(FVector2D(0.f, -30.f));
		PanelSlot->SetAutoSize(true);
	}

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(760.f);
	CombatPanel->SetContent(Size);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Size->AddChild(Column);

	EnemyText = MakeText(TEXT(""), 20, FLinearColor(1.f, 0.45f, 0.4f));
	TurnText = MakeText(TEXT(""), 16, FLinearColor(1.f, 0.9f, 0.4f));
	LogText = MakeText(TEXT(""), 15);
	LogText->SetAutoWrapText(true);

	Column->AddChildToVerticalBox(EnemyText)->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
	Column->AddChildToVerticalBox(TurnText)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
	Column->AddChildToVerticalBox(LogText)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	ActionBar = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(ActionBar);

	MakeActionButton(TEXT("1 · Attaquer"))->OnClicked.AddDynamic(this, &UGameHUDWidget::OnAttackClicked);
	MakeActionButton(FString::Printf(TEXT("2 · Coup puissant (%d EN)"), UCombatSubsystem::PowerStrikeCost))->OnClicked.AddDynamic(this, &UGameHUDWidget::OnPowerClicked);
	MakeActionButton(TEXT("3 · Défendre"))->OnClicked.AddDynamic(this, &UGameHUDWidget::OnDefendClicked);
	MakeActionButton(TEXT("4 · Fuir"))->OnClicked.AddDynamic(this, &UGameHUDWidget::OnFleeClicked);

	CombatPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UGameHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UCombatSubsystem>() : nullptr)
	{
		Combat->OnCombatLog.AddUniqueDynamic(this, &UGameHUDWidget::HandleLog);
		Combat->OnStateChanged.AddUniqueDynamic(this, &UGameHUDWidget::HandleStateChanged);
	}
}

void UGameHUDWidget::NativeDestruct()
{
	if (UCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UCombatSubsystem>() : nullptr)
	{
		Combat->OnCombatLog.RemoveDynamic(this, &UGameHUDWidget::HandleLog);
		Combat->OnStateChanged.RemoveDynamic(this, &UGameHUDWidget::HandleStateChanged);
	}
	Super::NativeDestruct();
}

void UGameHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetOwningPlayerPawn()))
	{
		if (const UCombatantComponent* H = Hero->GetCombatant())
		{
			StatusText->SetText(FText::FromString(FString::Printf(
				TEXT("PV %d/%d    Énergie %d/%d    Niveau %d  (XP %d/%d)"),
				H->HP, H->Stats.MaxHP, H->Energy, H->Stats.MaxEnergy, H->Level, H->XP, H->XPToNextLevel())));
		}
	}

	if (const UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		if (const UCombatantComponent* E = Combat->GetEnemyCombatant())
		{
			EnemyText->SetText(FText::FromString(FString::Printf(TEXT("%s    PV %d/%d%s"),
				*E->DisplayName, E->HP, E->Stats.MaxHP, E->bDefending ? TEXT("   (en garde)") : TEXT(""))));
		}
	}
}

void UGameHUDWidget::HandleLog(const FString& Message)
{
	LogLines.Add(Message);
	while (LogLines.Num() > 4)
	{
		LogLines.RemoveAt(0);
	}
	LogText->SetText(FText::FromString(FString::Join(LogLines, TEXT("\n"))));
}

void UGameHUDWidget::HandleStateChanged(ECombatState NewState)
{
	const bool bInCombat = NewState != ECombatState::None;
	CombatPanel->SetVisibility(bInCombat ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	HelpText->SetVisibility(bInCombat ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	ActionBar->SetIsEnabled(NewState == ECombatState::PlayerTurn);

	if (NewState == ECombatState::Intro)
	{
		LogLines.Reset();
		LogText->SetText(FText::GetEmpty());
	}

	FString Turn;
	switch (NewState)
	{
	case ECombatState::Intro:      Turn = TEXT("Début du combat"); break;
	case ECombatState::PlayerTurn: Turn = TEXT("Ton tour : choisis une action (clic ou touches 1-4)"); break;
	case ECombatState::Resolving:  Turn = TEXT("..."); break;
	case ECombatState::EnemyTurn:  Turn = TEXT("Tour de l'ennemi"); break;
	case ECombatState::Victory:    Turn = TEXT("VICTOIRE"); break;
	case ECombatState::Defeat:     Turn = TEXT("DÉFAITE"); break;
	case ECombatState::Fled:       Turn = TEXT("FUITE"); break;
	default: break;
	}
	TurnText->SetText(FText::FromString(Turn));
}

void UGameHUDWidget::Submit(ECombatAction Action)
{
	if (UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		Combat->SubmitPlayerAction(Action);
	}
}

void UGameHUDWidget::OnAttackClicked() { Submit(ECombatAction::Attack); }
void UGameHUDWidget::OnPowerClicked() { Submit(ECombatAction::PowerStrike); }
void UGameHUDWidget::OnDefendClicked() { Submit(ECombatAction::Defend); }
void UGameHUDWidget::OnFleeClicked() { Submit(ECombatAction::Flee); }
