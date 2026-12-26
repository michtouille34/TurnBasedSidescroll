#include "Game/TurnBasedPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroClasses.h"
#include "Combat/HeroItems.h"
#include "Combat/HeroSkills.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Player/SideScrollerCharacter.h"
#include "UI/CardChoiceWidget.h"
#include "UI/GameHUDWidget.h"
#include "TimerManager.h"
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
		Combat->OnRewardsAvailable.AddUniqueDynamic(this, &ATurnBasedPlayerController::ShowNextReward);
	}
	SetInputMode(FInputModeGameOnly());

	// Une image plus tard : le heros et le niveau sont alors prets.
	GetWorldTimerManager().SetTimerForNextTick(this, &ATurnBasedPlayerController::ShowClassChoice);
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

UCombatantComponent* ATurnBasedPlayerController::GetHeroCombatant() const
{
	const ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(GetPawn());
	return Hero ? Hero->GetCombatant() : nullptr;
}

void ATurnBasedPlayerController::ShowClassChoice()
{
	const UCombatantComponent* Hero = GetHeroCombatant();
	if (!Hero || Hero->HeroClass != EHeroClass::None)
	{
		return;
	}

	TArray<FChoiceCard> Cards;
	for (const HeroClasses::FInfo& Info : HeroClasses::GetAll())
	{
		Cards.Add({ Info.Name, Info.Description });
	}
	ShowCards(TEXT("CHOISIS TA CLASSE"), TEXT("Elle te suit toute la partie (clic ou touches 1 à 3)"), Cards, [this](int32 Index)
	{
		if (UCombatantComponent* Chosen = GetHeroCombatant())
		{
			HeroClasses::Apply(*Chosen, HeroClasses::GetAll()[Index].Class);
		}
	});
}

void ATurnBasedPlayerController::ShowNextReward()
{
	UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>();
	if (!Combat || !GetHeroCombatant())
	{
		return;
	}
	while (Combat->GetPendingSkillChoices() > 0)
	{
		Combat->ConsumeSkillChoice();
		if (ShowSkillChoice())
		{
			return;
		}
	}
	while (Combat->GetPendingItemChoices() > 0)
	{
		Combat->ConsumeItemChoice();
		if (ShowItemChoice())
		{
			return;
		}
	}
}

bool ATurnBasedPlayerController::ShowSkillChoice()
{
	const UCombatantComponent* Hero = GetHeroCombatant();
	const TArray<EHeroSkill> Choices = HeroSkills::RollChoices(Hero->Skills, UCardChoiceWidget::MaxCards);
	TArray<FChoiceCard> Cards;
	for (const EHeroSkill Skill : Choices)
	{
		const HeroSkills::FInfo& Info = HeroSkills::Get(Skill);
		Cards.Add({ Info.Name, Info.Description });
	}
	return ShowCards(FString::Printf(TEXT("NIVEAU %d !"), Hero->Level), TEXT("Choisis une compétence (clic ou touches 1 à 3)"), Cards,
		[this, Choices](int32 Index)
		{
			if (UCombatantComponent* Owner = GetHeroCombatant())
			{
				Owner->Skills.AddUnique(Choices[Index]);
			}
			ShowNextReward();
		});
}

bool ATurnBasedPlayerController::ShowItemChoice()
{
	const TArray<EHeroItem> Choices = HeroItems::RollChoices(GetHeroCombatant()->Items, UCardChoiceWidget::MaxCards);
	TArray<FChoiceCard> Cards;
	for (const EHeroItem Item : Choices)
	{
		const HeroItems::FInfo& Info = HeroItems::Get(Item);
		Cards.Add({ Info.Name, Info.Description });
	}
	return ShowCards(TEXT("BUTIN"), TEXT("Choisis un objet (clic ou touches 1 à 3)"), Cards,
		[this, Choices](int32 Index)
		{
			if (UCombatantComponent* Owner = GetHeroCombatant())
			{
				Owner->Items.AddUnique(Choices[Index]);
			}
			ShowNextReward();
		});
}

bool ATurnBasedPlayerController::ShowCards(const FString& Title, const FString& Subtitle, const TArray<FChoiceCard>& Cards, TFunction<void(int32)> OnChosen)
{
	CardWidget = Cards.Num() > 0 ? CreateWidget<UCardChoiceWidget>(this, UCardChoiceWidget::StaticClass()) : nullptr;
	if (!CardWidget)
	{
		return false;
	}
	CardWidget->Setup(Title, Subtitle, Cards);
	CardWidget->OnCardChosen.BindWeakLambda(this, [this, OnChosen = MoveTemp(OnChosen)](int32 Index)
	{
		CloseCards();
		OnChosen(Index);
	});
	CardWidget->AddToViewport(10);

	SetPause(true);
	SetShowMouseCursor(true);
	SetInputMode(FInputModeUIOnly());
	CardWidget->FocusFirstCard();
	return true;
}

void ATurnBasedPlayerController::CloseCards()
{
	if (CardWidget)
	{
		CardWidget->RemoveFromParent();
		CardWidget = nullptr;
	}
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
