#include "Combat/CombatSubsystem.h"

#include "Combat/CombatantComponent.h"
#include "Enemy/OverworldEnemy.h"
#include "Engine/World.h"
#include "Player/SideScrollerCharacter.h"
#include "TimerManager.h"

namespace
{
	constexpr float StepDelay = 0.9f;
}

UCombatantComponent* UCombatSubsystem::GetHeroCombatant() const
{
	return Hero.IsValid() ? Hero->GetCombatant() : nullptr;
}

UCombatantComponent* UCombatSubsystem::GetEnemyCombatant() const
{
	return Enemy.IsValid() ? Enemy->GetCombatant() : nullptr;
}

bool UCombatSubsystem::StartCombat(ASideScrollerCharacter* InHero, AOverworldEnemy* InEnemy, bool bHeroFirstStrike)
{
	if (IsInCombat() || !InHero || !InEnemy || !InHero->GetCombatant() || !InEnemy->GetCombatant())
	{
		return false;
	}

	Hero = InHero;
	Enemy = InEnemy;
	UCombatantComponent* H = InHero->GetCombatant();
	UCombatantComponent* E = InEnemy->GetCombatant();
	H->bDefending = false;
	E->bDefending = false;

	InHero->EnterCombat(InEnemy);
	InEnemy->EnterCombat(InHero);
	SetState(ECombatState::Intro);

	Log(FString::Printf(TEXT("Combat contre %s !"), *E->DisplayName));

	if (bHeroFirstStrike)
	{
		const int32 Damage = E->ReceiveDamage(H->Stats.Attack);
		Log(FString::Printf(TEXT("Attaque surprise ! %s subit %d dégâts."), *E->DisplayName, Damage));
		if (E->IsDead())
		{
			After(StepDelay, [this]() { EndCombat(ECombatState::Victory); });
		}
		else
		{
			After(StepDelay, [this]() { BeginHeroTurn(); });
		}
	}
	else
	{
		Log(FString::Printf(TEXT("%s t'a pris par surprise !"), *E->DisplayName));
		After(StepDelay, [this]() { BeginEnemyTurn(); });
	}
	return true;
}

void UCombatSubsystem::BeginHeroTurn()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	UCombatantComponent* H = GetHeroCombatant();
	H->bDefending = false;
	H->AddEnergy(1);
	SetState(ECombatState::PlayerTurn);
	Log(TEXT("À toi de jouer !"));
}

void UCombatSubsystem::SubmitPlayerAction(ECombatAction Action)
{
	if (State != ECombatState::PlayerTurn || !HasValidParticipants())
	{
		return;
	}

	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();

	switch (Action)
	{
	case ECombatAction::Attack:
	{
		const int32 Damage = E->ReceiveDamage(H->Stats.Attack + FMath::RandRange(-1, 2));
		Log(FString::Printf(TEXT("Tu attaques : %s subit %d dégâts."), *E->DisplayName, Damage));
		break;
	}
	case ECombatAction::PowerStrike:
	{
		if (!H->SpendEnergy(PowerStrikeCost))
		{
			Log(FString::Printf(TEXT("Pas assez d'énergie (%d requis)."), PowerStrikeCost));
			return; // le joueur peut choisir autre chose
		}
		const int32 Damage = E->ReceiveDamage(H->Stats.Attack * 2 + FMath::RandRange(0, 3));
		Log(FString::Printf(TEXT("Coup puissant ! %s subit %d dégâts."), *E->DisplayName, Damage));
		break;
	}
	case ECombatAction::Defend:
	{
		H->bDefending = true;
		H->AddEnergy(2);
		Log(TEXT("Tu te mets en garde (+2 énergie)."));
		break;
	}
	case ECombatAction::Flee:
	{
		if (!E->bCanFleeFrom)
		{
			Log(TEXT("Impossible de fuir ce combat !"));
			return;
		}
		const int32 Chance = FMath::Clamp(50 + (H->Stats.Speed - E->Stats.Speed) * 8, 15, 90);
		if (FMath::RandRange(1, 100) <= Chance)
		{
			EndCombat(ECombatState::Fled);
			return;
		}
		Log(TEXT("La fuite a échoué !"));
		break;
	}
	}

	SetState(ECombatState::Resolving);
	After(StepDelay, [this]() { AfterHeroAction(); });
}

void UCombatSubsystem::AfterHeroAction()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	if (GetEnemyCombatant()->IsDead())
	{
		EndCombat(ECombatState::Victory);
	}
	else
	{
		BeginEnemyTurn();
	}
}

void UCombatSubsystem::BeginEnemyTurn()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	SetState(ECombatState::EnemyTurn);

	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();
	E->bDefending = false;

	// IA simple : se protege parfois quand elle est faible, sinon attaque (parfois fort).
	const bool bLowHP = E->HP * 10 < E->Stats.MaxHP * 3;
	const int32 Roll = FMath::RandRange(1, 100);
	if (bLowHP && Roll <= 30)
	{
		E->bDefending = true;
		Log(FString::Printf(TEXT("%s se protège."), *E->DisplayName));
	}
	else if (Roll > 75)
	{
		const int32 Damage = H->ReceiveDamage(FMath::RoundToInt(E->Stats.Attack * 1.5f));
		Log(FString::Printf(TEXT("%s lance une attaque lourde : tu subis %d dégâts !"), *E->DisplayName, Damage));
	}
	else
	{
		const int32 Damage = H->ReceiveDamage(E->Stats.Attack + FMath::RandRange(-1, 1));
		Log(FString::Printf(TEXT("%s attaque : tu subis %d dégâts."), *E->DisplayName, Damage));
	}

	After(StepDelay, [this]()
	{
		if (!HasValidParticipants())
		{
			Abort();
		}
		else if (GetHeroCombatant()->IsDead())
		{
			EndCombat(ECombatState::Defeat);
		}
		else
		{
			BeginHeroTurn();
		}
	});
}

void UCombatSubsystem::EndCombat(ECombatState Result)
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	SetState(Result);

	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();

	switch (Result)
	{
	case ECombatState::Victory:
	{
		Log(FString::Printf(TEXT("Victoire ! %s est vaincu. +%d XP"), *E->DisplayName, E->XPReward));
		const int32 Levels = H->GainXP(E->XPReward);
		if (Levels > 0)
		{
			Log(FString::Printf(TEXT("Niveau %d atteint ! Stats améliorées, PV restaurés."), H->Level));
		}
		After(1.5f, [this]()
		{
			if (Enemy.IsValid())
			{
				Enemy->OnDefeated();
			}
			Finish(false);
		});
		break;
	}
	case ECombatState::Defeat:
	{
		Log(TEXT("Tu es K.O... Retour au dernier checkpoint."));
		After(1.8f, [this]()
		{
			if (Hero.IsValid())
			{
				Hero->RespawnAtCheckpoint();
			}
			if (Enemy.IsValid())
			{
				Enemy->GetCombatant()->RestoreFull();
				Enemy->ExitCombat(2.f);
			}
			Finish(false);
		});
		break;
	}
	case ECombatState::Fled:
	{
		Log(TEXT("Tu prends la fuite !"));
		After(0.8f, [this]()
		{
			if (Enemy.IsValid())
			{
				Enemy->ExitCombat(2.5f);
			}
			Finish(true);
		});
		break;
	}
	default:
		Finish(false);
		break;
	}
}

void UCombatSubsystem::Finish(bool bKnockbackHero)
{
	if (Hero.IsValid())
	{
		Hero->ExitCombat(bKnockbackHero ? Enemy.Get() : nullptr);
	}
	Hero.Reset();
	Enemy.Reset();
	SetState(ECombatState::None);
}

void UCombatSubsystem::Abort()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StepTimer);
	}
	if (Enemy.IsValid())
	{
		Enemy->ExitCombat(1.f);
	}
	Finish(false);
}

bool UCombatSubsystem::HasValidParticipants() const
{
	return Hero.IsValid() && Enemy.IsValid() && Hero->GetCombatant() && Enemy->GetCombatant();
}

void UCombatSubsystem::SetState(ECombatState NewState)
{
	State = NewState;
	OnStateChanged.Broadcast(NewState);
}

void UCombatSubsystem::Log(const FString& Message)
{
	UE_LOG(LogTemp, Log, TEXT("[Combat] %s"), *Message);
	OnCombatLog.Broadcast(Message);
}

void UCombatSubsystem::After(float Seconds, TFunction<void()> Callback)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StepTimer,
			FTimerDelegate::CreateWeakLambda(this, [Callback = MoveTemp(Callback)]() { Callback(); }),
			Seconds, false);
	}
}
