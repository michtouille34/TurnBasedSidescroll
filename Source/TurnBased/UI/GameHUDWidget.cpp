#include "UI/GameHUDWidget.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroClasses.h"
#include "Combat/HeroItems.h"
#include "Combat/HeroSkills.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Player/SideScrollerCharacter.h"

namespace
{
	constexpr float PanelWidth = 760.f;

	constexpr float DamageNumberLifetime = 1.1f;
	constexpr float DamageNumberRise = 90.f;
}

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

	SkillsText = MakeText(TEXT(""), 14, FLinearColor(1.f, 0.8f, 0.1f));
	if (UCanvasPanelSlot* SkillsSlot = Root->AddChildToCanvas(SkillsText))
	{
		SkillsSlot->SetAnchors(FAnchors(0.f, 0.f));
		SkillsSlot->SetPosition(FVector2D(30.f, 90.f));
		SkillsSlot->SetAutoSize(true);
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
	Size->SetWidthOverride(PanelWidth);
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

	// Barre de timing : se remplit jusqu'a l'impact du coup.
	TimingText = MakeText(TEXT(""), 20);
	TimingBar = WidgetTree->ConstructWidget<UProgressBar>();

	UBorder* ZoneFill = WidgetTree->ConstructWidget<UBorder>();
	ZoneFill->SetBrushColor(FLinearColor(0.1f, 0.9f, 0.2f, 0.45f));
	TimingZone = WidgetTree->ConstructWidget<USizeBox>();
	TimingZone->AddChild(ZoneFill);

	UOverlay* TimingOverlay = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* BarSlot = TimingOverlay->AddChildToOverlay(TimingBar);
	BarSlot->SetHorizontalAlignment(HAlign_Fill);
	BarSlot->SetVerticalAlignment(VAlign_Fill);
	UOverlaySlot* ZoneSlot = TimingOverlay->AddChildToOverlay(TimingZone);
	ZoneSlot->SetHorizontalAlignment(HAlign_Right);
	ZoneSlot->SetVerticalAlignment(VAlign_Fill);

	TimingRow = WidgetTree->ConstructWidget<USizeBox>();
	TimingRow->SetHeightOverride(40.f);
	TimingRow->AddChild(TimingOverlay);
	Column->AddChildToVerticalBox(TimingText)->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
	Column->AddChildToVerticalBox(TimingRow)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	// Hidden (et pas Collapsed) pour que le panneau ne change pas de taille.
	TimingText->SetVisibility(ESlateVisibility::Hidden);
	TimingRow->SetVisibility(ESlateVisibility::Hidden);

	ActionBar = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(ActionBar);

	MakeActionButton(TEXT("1 · Attaquer"))->OnClicked.AddDynamic(this, &UGameHUDWidget::OnAttackClicked);
	UButton* PowerButton = MakeActionButton(FString::Printf(TEXT("2 · Coup puissant (%d EN)"), UCombatSubsystem::PowerStrikeCost));
	PowerButton->OnClicked.AddDynamic(this, &UGameHUDWidget::OnPowerClicked);
	PowerButtonText = Cast<UTextBlock>(PowerButton->GetContent());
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
		Combat->OnHit.AddUniqueDynamic(this, &UGameHUDWidget::HandleHit);
	}
}

void UGameHUDWidget::NativeDestruct()
{
	if (UCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UCombatSubsystem>() : nullptr)
	{
		Combat->OnCombatLog.RemoveDynamic(this, &UGameHUDWidget::HandleLog);
		Combat->OnStateChanged.RemoveDynamic(this, &UGameHUDWidget::HandleStateChanged);
		Combat->OnHit.RemoveDynamic(this, &UGameHUDWidget::HandleHit);
	}
	Super::NativeDestruct();
}

void UGameHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateDamageNumbers(InDeltaTime);

	if (const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetOwningPlayerPawn()))
	{
		if (const UCombatantComponent* H = Hero->GetCombatant())
		{
			StatusText->SetText(FText::FromString(FString::Printf(
				TEXT("PV %d/%d    Énergie %d/%d    Niveau %d  (XP %d/%d)"),
				H->HP, H->Stats.MaxHP, H->Energy, H->Stats.MaxEnergy, H->Level, H->XP, H->XPToNextLevel())));

			TArray<FString> SkillNames;
			if (H->HeroClass != EHeroClass::None)
			{
				FString ClassName = HeroClasses::GetName(H->HeroClass);
				const int32 Rage = FMath::RoundToInt((H->GetRageMultiplier() - 1.f) * 100.f);
				if (Rage > 0)
				{
					ClassName += FString::Printf(TEXT(" (rage +%d %%)"), Rage);
				}
				SkillNames.Add(ClassName);
			}
			for (const EHeroSkill Skill : H->Skills)
			{
				SkillNames.Add(HeroSkills::Get(Skill).Name);
			}
			TArray<FString> ItemNames;
			const UCombatSubsystem* CombatState = GetWorld()->GetSubsystem<UCombatSubsystem>();
			for (const EHeroItem Item : H->Items)
			{
				FString ItemName = HeroItems::Get(Item).Name;
				const int32 Combo = CombatState ? CombatState->GetComboPercent() : 0;
				if (Item == EHeroItem::Metronome && Combo > 0)
				{
					ItemName += FString::Printf(TEXT(" (+%d %%)"), Combo);
				}
				ItemNames.Add(ItemName);
			}
			FString Build = FString::Join(SkillNames, TEXT("  ·  "));
			if (ItemNames.Num() > 0)
			{
				Build += TEXT("\nObjets : ") + FString::Join(ItemNames, TEXT("  ·  "));
			}
			SkillsText->SetText(FText::FromString(Build));
		}
	}

	if (const UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		UpdateTimingBar(*Combat);

		if (const UCombatantComponent* E = Combat->GetEnemyCombatant())
		{
			EnemyText->SetText(FText::FromString(FString::Printf(TEXT("%s    PV %d/%d%s%s%s"),
				*E->DisplayName, E->HP, E->Stats.MaxHP,
				E->Poison > 0 ? *FString::Printf(TEXT("   Poison %d"), E->Poison) : TEXT(""),
				E->bDefending ? TEXT("   (en garde)") : TEXT(""),
				Combat->IsEnemyPreparingHeavyAttack() ? TEXT("   !! ATTAQUE LOURDE !!") : TEXT(""))));
		}
	}
}

void UGameHUDWidget::UpdateTimingBar(const UCombatSubsystem& Combat)
{
	const bool bActive = Combat.IsStrikeActive();
	const ESlateVisibility TimingVisibility = bActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
	TimingText->SetVisibility(TimingVisibility);
	TimingRow->SetVisibility(TimingVisibility);
	if (!bActive)
	{
		return;
	}
	TimingZone->SetWidthOverride(PanelWidth * (1.f - Combat.GetTimingWindowStart()));

	const bool bParry = Combat.GetState() == ECombatState::EnemyTurn;
	FString Hint = bParry
		? TEXT("PARE ! Espace / A dans la zone verte")
		: TEXT("FRAPPE ! Espace / A dans la zone verte");
	FLinearColor BarColor(0.9f, 0.9f, 0.9f);
	if (Combat.WasTimingAttempted())
	{
		const bool bSuccess = Combat.WasTimingSuccessful();
		Hint = bSuccess ? TEXT("Réussi !") : TEXT("Trop tôt !");
		BarColor = bSuccess ? FLinearColor(1.f, 0.8f, 0.1f) : FLinearColor(0.8f, 0.1f, 0.1f);
	}
	else if (Combat.IsInTimingWindow())
	{
		BarColor = FLinearColor(0.1f, 0.9f, 0.2f);
	}
	TimingText->SetText(FText::FromString(Hint));
	TimingBar->SetPercent(Combat.GetStrikeProgress());
	TimingBar->SetFillColorAndOpacity(BarColor);
}

void UGameHUDWidget::HandleHit(AActor* Target, int32 Damage, bool bTimed)
{
	UCanvasPanel* Root = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Root || !Target)
	{
		return;
	}

	// Dore = coup parfait ou parade, rouge = degats subis, blanc = degats infliges.
	const bool bHeroHit = Target == GetOwningPlayerPawn();
	const FLinearColor Color = bTimed ? FLinearColor(1.f, 0.8f, 0.1f)
		: bHeroHit ? FLinearColor(1.f, 0.25f, 0.2f)
		: FLinearColor::White;
	const FString Label = Damage > 0 ? FString::Printf(TEXT("-%d"), Damage) : FString(TEXT("Esquive !"));
	UTextBlock* Text = MakeText(Label, bTimed ? 44 : 34, Color);
	Text->SetVisibility(ESlateVisibility::Hidden); // affiche une fois place, au prochain tick
	if (UCanvasPanelSlot* TextSlot = Root->AddChildToCanvas(Text))
	{
		TextSlot->SetAutoSize(true);
		TextSlot->SetAlignment(FVector2D(0.5f, 1.f));
	}

	FVector Origin, Extent;
	Target->GetActorBounds(true, Origin, Extent);
	FDamageNumber& Number = DamageNumbers.AddDefaulted_GetRef();
	Number.Text = Text;
	Number.WorldLocation = Origin + FVector(0.f, 0.f, Extent.Z);
}

void UGameHUDWidget::UpdateDamageNumbers(float DeltaTime)
{
	for (int32 Index = DamageNumbers.Num() - 1; Index >= 0; --Index)
	{
		FDamageNumber& Number = DamageNumbers[Index];
		Number.Age += DeltaTime;
		UTextBlock* Text = Number.Text.Get();
		if (!Text || Number.Age >= DamageNumberLifetime)
		{
			if (Text)
			{
				Text->RemoveFromParent();
			}
			DamageNumbers.RemoveAt(Index);
			continue;
		}

		FVector2D ScreenPosition;
		const bool bOnScreen = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
			GetOwningPlayer(), Number.WorldLocation, ScreenPosition, true);
		Text->SetVisibility(bOnScreen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (UCanvasPanelSlot* TextSlot = Cast<UCanvasPanelSlot>(Text->Slot))
		{
			const float Alpha = Number.Age / DamageNumberLifetime;
			TextSlot->SetPosition(ScreenPosition - FVector2D(0.f, DamageNumberRise * Alpha));
			Text->SetRenderOpacity(1.f - Alpha * Alpha);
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

		// Le cout depend des competences du heros.
		const UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>();
		if (Combat && PowerButtonText)
		{
			PowerButtonText->SetText(FText::FromString(FString::Printf(TEXT("2 · Coup puissant (%d EN)"), Combat->GetPowerStrikeCost())));
		}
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
	// Un clic donne le focus au bouton, qui capterait ensuite Espace a la place du jeu.
	UWidgetBlueprintLibrary::SetFocusToGameViewport();

	if (UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		Combat->SubmitPlayerAction(Action);
	}
}

void UGameHUDWidget::OnAttackClicked() { Submit(ECombatAction::Attack); }
void UGameHUDWidget::OnPowerClicked() { Submit(ECombatAction::PowerStrike); }
void UGameHUDWidget::OnDefendClicked() { Submit(ECombatAction::Defend); }
void UGameHUDWidget::OnFleeClicked() { Submit(ECombatAction::Flee); }
