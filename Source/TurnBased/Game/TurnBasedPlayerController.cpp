#include "Game/TurnBasedPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroSkills.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Player/SideScrollerCharacter.h"
#include "UI/GameHUDWidget.h"
#include "UI/SkillChoiceWidget.h"
#include "UI/VictoryWidget.h"

void ATurnBasedPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	HUDWidget = CreateWidget<UGameHUDWidget>(this, UGameHUDWidget::StaticClass());
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
	}

	if (UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		Combat->OnStateChanged.AddUniqueDynamic(this, &ATurnBasedPlayerController::HandleCombatStateChanged);
		Combat->OnLevelCompleted.AddUniqueDynamic(this, &ATurnBasedPlayerController::HandleLevelCompleted);
		Combat->OnSkillChoiceAvailable.AddUniqueDynamic(this, &ATurnBasedPlayerController::ShowSkillChoice);
	}
	SetInputMode(FInputModeGameOnly());
}

void ATurnBasedPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ATurnBasedPlayerController::ChooseAttack);
	InputComponent->BindKey(EKeys::NumPadOne, IE_Pressed, this, &ATurnBasedPlayerController::ChooseAttack);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ATurnBasedPlayerController::ChoosePower);
	InputComponent->BindKey(EKeys::NumPadTwo, IE_Pressed, this, &ATurnBasedPlayerController::ChoosePower);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ATurnBasedPlayerController::ChooseDefend);
	InputComponent->BindKey(EKeys::NumPadThree, IE_Pressed, this, &ATurnBasedPlayerController::ChooseDefend);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ATurnBasedPlayerController::ChooseFlee);
	InputComponent->BindKey(EKeys::NumPadFour, IE_Pressed, this, &ATurnBasedPlayerController::ChooseFlee);
	// Clavier AZERTY : & é " ' sans Maj
	InputComponent->BindKey(EKeys::Ampersand, IE_Pressed, this, &ATurnBasedPlayerController::ChooseAttack);
	InputComponent->BindKey(EKeys::E_AccentAigu, IE_Pressed, this, &ATurnBasedPlayerController::ChoosePower);
	InputComponent->BindKey(EKeys::Quote, IE_Pressed, this, &ATurnBasedPlayerController::ChooseDefend);
	InputComponent->BindKey(EKeys::Apostrophe, IE_Pressed, this, &ATurnBasedPlayerController::ChooseFlee);
}

void ATurnBasedPlayerController::Choose(ECombatAction Action)
{
	if (UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		Combat->SubmitPlayerAction(Action);
	}
}

void ATurnBasedPlayerController::HandleLevelCompleted()
{
	if (VictoryWidget)
	{
		return;
	}
	if (HUDWidget)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	VictoryWidget = CreateWidget<UVictoryWidget>(this, UVictoryWidget::StaticClass());
	if (!VictoryWidget)
	{
		return;
	}
	VictoryWidget->AddToViewport(10);

	// Le heros ne bouge plus : seul l'ecran de victoire recoit les entrees.
	if (GetPawn())
	{
		GetPawn()->DisableInput(this);
	}
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly());
	VictoryWidget->FocusReplayButton();
}

void ATurnBasedPlayerController::ShowSkillChoice()
{
	const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetPawn());
	const TArray<EHeroSkill> Choices = Hero
		? HeroSkills::RollChoices(Hero->GetCombatant()->Skills, USkillChoiceWidget::MaxChoices)
		: TArray<EHeroSkill>();
	SkillChoiceWidget = Choices.Num() > 0
		? CreateWidget<USkillChoiceWidget>(this, USkillChoiceWidget::StaticClass())
		: nullptr;
	if (!SkillChoiceWidget)
	{
		CloseSkillChoice();
		return;
	}

	SkillChoiceWidget->Setup(Choices, Hero->GetCombatant()->Level);
	SkillChoiceWidget->OnSkillChosen.BindUObject(this, &ATurnBasedPlayerController::HandleSkillChosen);
	SkillChoiceWidget->AddToViewport(10);

	SetPause(true);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly());
	SkillChoiceWidget->FocusFirstCard();
}

void ATurnBasedPlayerController::HandleSkillChosen(EHeroSkill Skill)
{
	if (const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetPawn()))
	{
		Hero->GetCombatant()->Skills.AddUnique(Skill);
	}
	if (SkillChoiceWidget)
	{
		SkillChoiceWidget->RemoveFromParent();
		SkillChoiceWidget = nullptr;
	}

	// Plusieurs niveaux gagnes d'un coup : un choix par niveau.
	UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>();
	if (Combat)
	{
		Combat->ConsumeSkillChoice();
	}
	if (Combat && Combat->GetPendingSkillChoices() > 0)
	{
		ShowSkillChoice();
	}
	else
	{
		CloseSkillChoice();
	}
}

void ATurnBasedPlayerController::CloseSkillChoice()
{
	SetPause(false);
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
}

void ATurnBasedPlayerController::HandleCombatStateChanged(ECombatState NewState)
{
	const bool bInCombat = NewState != ECombatState::None;
	SetShowMouseCursor(bInCombat);
	if (bInCombat)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}
