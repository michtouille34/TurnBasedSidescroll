#include "Game/TurnBasedPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Combat/CombatSubsystem.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "UI/GameHUDWidget.h"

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
