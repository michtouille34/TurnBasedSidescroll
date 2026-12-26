#include "Combat/CombatSubsystem.h"

#include "Combat/CombatantComponent.h"
#include "Combat/CombatFeedbackComponent.h"
#include "Enemy/OverworldEnemy.h"
#include "Engine/World.h"
#include "Player/SideScrollerCharacter.h"
#include "TimerManager.h"

namespace
{
	constexpr float StepDelay = 0.9f;

	// Duree de l'elan avant l'impact (temps laisse au joueur pour viser le bon moment).
	constexpr float HeroWindup = 1.2f;
	constexpr float HeroPowerWindup = 1.5f;
	constexpr float EnemyWindupMin = 1.3f;
	constexpr float EnemyWindupMax = 1.9f;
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
	H->BeginCombat();
	E->BeginCombat();
	bEnemyHeavyAttackPlanned = false;
	HeroTurnCount = 0;
	ComboCount = 0;
	bSpringLoaded = false;
	bEnemyStunned = false;

	InHero->EnterCombat(InEnemy);
	InEnemy->EnterCombat(InHero);
	SetState(ECombatState::Intro);

	Log(FString::Printf(TEXT("Combat contre %s !"), *E->DisplayName));
	switch (E->Trait)
	{
	case ECombatTrait::Evasive: Log(TEXT("Insaisissable : seul un coup parfait la touche à coup sûr.")); break;
	case ECombatTrait::Undying: Log(TEXT("Mort-vivant : il pourrait bien se relever...")); break;
	case ECombatTrait::Charger: Log(TEXT("Colosse : il charge régulièrement un coup dévastateur.")); break;
	default: break;
	}

	if (bHeroFirstStrike)
	{
		const bool bHeavyLanding = H->HasSkill(EHeroSkill::HeavyLanding);
		const int32 Damage = E->ReceiveDamage(H->Stats.Attack, (bHeavyLanding ? 2.f : 1.f) * GetHeroDamageMultiplier());
		NotifyHit(InEnemy, Damage, bHeavyLanding, false);
		Log(FString::Printf(TEXT("Attaque surprise ! %s subit %d dégâts."), *E->DisplayName, Damage));
		if (H->HasItem(EHeroItem::BlackVial))
		{
			E->Poison += VialPoison;
		}
		if (H->HasItem(EHeroItem::IronBoots))
		{
			bEnemyStunned = true;
			Log(FString::Printf(TEXT("%s est assommé !"), *E->DisplayName));
		}
		if (E->IsDead())
		{
			After(StepDelay, [this]() { AfterHeroAction(); });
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

	// L'ennemi choisit son attaque lourde des maintenant, pour que le joueur puisse y repondre.
	// Le Colosse suit un rythme fixe (tours 2, 5, 8...), les autres tirent au sort.
	++HeroTurnCount;
	const bool bCharger = GetEnemyCombatant()->Trait == ECombatTrait::Charger;
	bEnemyHeavyAttackPlanned = bCharger
		? HeroTurnCount % ChargeInterval == ChargeInterval - 1
		: FMath::RandRange(1, 100) <= HeavyAttackChance;

	SetState(ECombatState::PlayerTurn);
	if (bEnemyHeavyAttackPlanned && bCharger)
	{
		Log(FString::Printf(TEXT("%s charge un coup DÉVASTATEUR ! Défends-toi !"), *GetEnemyCombatant()->DisplayName));
	}
	else if (bEnemyHeavyAttackPlanned)
	{
		Log(FString::Printf(TEXT("%s arme une attaque lourde ! Défends-toi ou finis-le vite."), *GetEnemyCombatant()->DisplayName));
	}
	else
	{
		Log(TEXT("À toi de jouer !"));
	}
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
		SetState(ECombatState::Resolving);
		BeginStrike(HeroWindup, [this](bool bPerfect) { ResolveHeroStrike(false, bPerfect); });
		return;
	}
	case ECombatAction::PowerStrike:
	{
		if (!H->SpendEnergy(GetPowerStrikeCost()))
		{
			Log(FString::Printf(TEXT("Pas assez d'énergie (%d requis)."), GetPowerStrikeCost()));
			return; // le joueur peut choisir autre chose
		}
		SetState(ECombatState::Resolving);
		BeginStrike(HeroPowerWindup, [this](bool bPerfect) { ResolveHeroStrike(true, bPerfect); });
		return;
	}
	case ECombatAction::Defend:
	{
		H->bDefending = true;
		H->AddEnergy(2);
		bSpringLoaded = H->HasItem(EHeroItem::CoiledSpring);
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

void UCombatSubsystem::BeginStrike(float Windup, TFunction<void(bool)> OnImpact)
{
	const UWorld* World = GetWorld();
	StrikeStartTime = World ? World->GetTimeSeconds() : 0.f;
	StrikeWindup = Windup;
	bTimingAttempted = false;
	bTimingSuccess = false;
	bStrikeActive = true;

	After(Windup, [this, OnImpact = MoveTemp(OnImpact)]()
	{
		bStrikeActive = false;
		OnImpact(bTimingSuccess);
	});
}

void UCombatSubsystem::SubmitTimedPress()
{
	if (!bStrikeActive || bTimingAttempted)
	{
		return;
	}
	bTimingSuccess = IsInTimingWindow();
	bTimingAttempted = true;
}

float UCombatSubsystem::GetStrikeProgress() const
{
	const UWorld* World = GetWorld();
	if (!bStrikeActive || !World || StrikeWindup <= 0.f)
	{
		return 0.f;
	}
	return FMath::Clamp((World->GetTimeSeconds() - StrikeStartTime) / StrikeWindup, 0.f, 1.f);
}

bool UCombatSubsystem::IsInTimingWindow() const
{
	return bStrikeActive && (1.f - GetStrikeProgress()) * StrikeWindup <= GetTimingWindow();
}

bool UCombatSubsystem::HeroHasSkill(EHeroSkill Skill) const
{
	const UCombatantComponent* H = GetHeroCombatant();
	return H && H->HasSkill(Skill);
}

int32 UCombatSubsystem::GetPowerStrikeCost() const
{
	return HeroHasSkill(EHeroSkill::Thrifty) ? PowerStrikeCost - 1 : PowerStrikeCost;
}

int32 UCombatSubsystem::GetComboPercent() const
{
	const UCombatantComponent* H = GetHeroCombatant();
	return H && H->HasItem(EHeroItem::Metronome) ? FMath::Min(ComboCount * 10, 50) : 0;
}

float UCombatSubsystem::GetHeroDamageMultiplier() const
{
	const UCombatantComponent* H = GetHeroCombatant();
	const UCombatantComponent* E = GetEnemyCombatant();
	if (!H || !E)
	{
		return 1.f;
	}
	float Multiplier = H->GetRageMultiplier() * (1.f + GetComboPercent() / 100.f);
	if (H->HasItem(EHeroItem::CrackedAmulet) && H->HP * 100 < H->Stats.MaxHP * 40)
	{
		Multiplier *= 1.5f;
	}
	if (H->HasItem(EHeroItem::ExecutionerAxe) && E->HP * 100 < E->Stats.MaxHP * 35)
	{
		Multiplier *= 1.5f;
	}
	return Multiplier;
}

float UCombatSubsystem::GetTimingWindow() const
{
	return HeroHasSkill(EHeroSkill::KeenEye) ? KeenEyeTimingWindow : TimingWindow;
}

float UCombatSubsystem::GetTimingWindowStart() const
{
	return StrikeWindup > 0.f ? FMath::Clamp(1.f - GetTimingWindow() / StrikeWindup, 0.f, 1.f) : 1.f;
}

const AActor* UCombatSubsystem::GetStrikeAttacker() const
{
	if (!bStrikeActive)
	{
		return nullptr;
	}
	if (State == ECombatState::EnemyTurn)
	{
		return Enemy.Get();
	}
	return Hero.Get();
}

void UCombatSubsystem::NotifyHit(AActor* Target, int32 Damage, bool bHeavy, bool bTimed)
{
	if (!Target)
	{
		return;
	}
	if (UCombatFeedbackComponent* Feedback = Target->FindComponentByClass<UCombatFeedbackComponent>())
	{
		Feedback->PlayHit(bHeavy ? 1.8f : 1.f);
	}
	if (Hero.IsValid())
	{
		Hero->ShakeCamera(bHeavy ? 22.f : 10.f);
	}
	OnHit.Broadcast(Target, Damage, bTimed);
}

void UCombatSubsystem::ResolveHeroStrike(bool bPowerStrike, bool bPerfect)
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();

	if (E->Trait == ECombatTrait::Evasive && !bPerfect && FMath::RandRange(1, 100) <= DodgeChance)
	{
		Log(FString::Printf(TEXT("%s esquive ! Vise la zone verte pour la toucher à coup sûr."), *E->DisplayName));
		OnHit.Broadcast(Enemy.Get(), 0, false);
		UpdateCombo(false);
		bSpringLoaded = false;
		After(StepDelay, [this]() { AfterHeroAction(); });
		return;
	}

	const int32 RawDamage = bPowerStrike
		? H->Stats.Attack * 2 + FMath::RandRange(0, 3)
		: H->Stats.Attack + FMath::RandRange(-1, 2);
	const int32 Damage = E->ReceiveDamage(RawDamage,
		H->GetStrikeMultiplier(bPerfect) * GetHeroDamageMultiplier() * (bSpringLoaded ? 1.6f : 1.f));
	bSpringLoaded = false;
	UpdateCombo(bPerfect);
	if (bPerfect && H->HasItem(EHeroItem::PoisonDagger))
	{
		E->Poison += DaggerPoison;
	}
	const int32 Healed = H->HasSkill(EHeroSkill::Vampirism) ? H->Heal(FMath::Max(1, Damage / 4)) : 0;
	NotifyHit(Enemy.Get(), Damage, bPowerStrike, bPerfect);
	PerfectHitCount += bPerfect ? 1 : 0;
	Log(FString::Printf(TEXT("%s%s %s subit %d dégâts.%s"),
		bPerfect ? TEXT("PARFAIT ! ") : TEXT(""),
		bPowerStrike ? TEXT("Coup puissant !") : TEXT("Tu attaques :"),
		*E->DisplayName, Damage,
		Healed > 0 ? *FString::Printf(TEXT(" (+%d PV)"), Healed) : TEXT("")));

	After(StepDelay, [this]() { AfterHeroAction(); });
}

void UCombatSubsystem::AfterHeroAction()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	if (!GetEnemyCombatant()->IsDead())
	{
		BeginEnemyTurn();
	}
	else if (ReviveEnemyOrWin())
	{
		After(StepDelay, [this]() { BeginEnemyTurn(); });
	}
}

bool UCombatSubsystem::ReviveEnemyOrWin()
{
	UCombatantComponent* E = GetEnemyCombatant();
	if (E->TryRevive())
	{
		Log(FString::Printf(TEXT("%s se relève avec %d PV !"), *E->DisplayName, E->HP));
		return true;
	}
	EndCombat(ECombatState::Victory);
	return false;
}

void UCombatSubsystem::BeginEnemyTurn()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	SetState(ECombatState::EnemyTurn);

	UCombatantComponent* E = GetEnemyCombatant();
	E->bDefending = false;
	if (E->Poison <= 0)
	{
		PerformEnemyAction();
		return;
	}

	const int32 Damage = E->Poison * (GetHeroCombatant()->HasItem(EHeroItem::BlackVial) ? 2 : 1);
	--E->Poison;
	E->LoseHP(Damage);
	NotifyHit(Enemy.Get(), Damage, false, false);
	Log(FString::Printf(TEXT("Le poison ronge %s : %d dégâts."), *E->DisplayName, Damage));
	After(StepDelay, [this]()
	{
		if (!HasValidParticipants())
		{
			Abort();
		}
		else if (!GetEnemyCombatant()->IsDead())
		{
			PerformEnemyAction();
		}
		else if (ReviveEnemyOrWin())
		{
			After(StepDelay, [this]() { PerformEnemyAction(); });
		}
	});
}

void UCombatSubsystem::PerformEnemyAction()
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	UCombatantComponent* E = GetEnemyCombatant();
	if (bEnemyStunned)
	{
		bEnemyStunned = false;
		bEnemyHeavyAttackPlanned = false;
		Log(FString::Printf(TEXT("%s est encore sonné et perd son tour."), *E->DisplayName));
		After(StepDelay, [this]() { AfterEnemyAction(); });
		return;
	}

	// IA simple : execute l'attaque lourde annoncee, sinon se protege parfois
	// quand elle est faible, sinon attaque normalement.
	const bool bHeavyAttack = bEnemyHeavyAttackPlanned;
	const bool bLowHP = E->HP * 10 < E->Stats.MaxHP * 3;
	if (!bHeavyAttack && bLowHP && FMath::RandRange(1, 100) <= 40)
	{
		E->bDefending = true;
		Log(FString::Printf(TEXT("%s se protège."), *E->DisplayName));
		After(StepDelay, [this]() { AfterEnemyAction(); });
		return;
	}

	// Elan de duree variable : la parade demande de regarder la barre, pas d'apprendre un rythme.
	const float Windup = FMath::FRandRange(EnemyWindupMin, EnemyWindupMax);
	BeginStrike(Windup, [this, bHeavyAttack](bool bParry) { ResolveEnemyStrike(bHeavyAttack, bParry); });
}

void UCombatSubsystem::ResolveEnemyStrike(bool bHeavyAttack, bool bParry)
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();
	bEnemyHeavyAttackPlanned = false;

	const int32 RawDamage = bHeavyAttack
		? FMath::RoundToInt(E->Stats.Attack * (E->Trait == ECombatTrait::Charger ? ChargeMultiplier : HeavyAttackMultiplier))
		: E->Stats.Attack + FMath::RandRange(-1, 1);
	const bool bSecondWindReady = H->IsSecondWindReady();
	const int32 Damage = H->ReceiveDamage(RawDamage, bParry ? ParryMultiplier : 1.f);
	NotifyHit(Hero.Get(), Damage, bHeavyAttack, bParry);
	ParryCount += bParry ? 1 : 0;
	UpdateCombo(bParry);
	if (bParry && H->HasItem(EHeroItem::CounterGlove))
	{
		H->AddEnergy(2);
	}
	Log(FString::Printf(TEXT("%s%s %s : tu subis %d dégâts."),
		bParry ? TEXT("PARADE ! ") : TEXT(""),
		*E->DisplayName,
		bHeavyAttack ? TEXT("lance son attaque lourde") : TEXT("attaque"),
		Damage));

	if (bSecondWindReady && !H->IsSecondWindReady())
	{
		Log(TEXT("Second souffle ! Tu tiens encore debout."));
	}
	if (bParry && !H->IsDead() && H->HasSkill(EHeroSkill::Riposte))
	{
		const int32 RiposteDamage = E->ReceiveDamage(H->Stats.Attack, 0.5f * GetHeroDamageMultiplier());
		NotifyHit(Enemy.Get(), RiposteDamage, false, false);
		Log(FString::Printf(TEXT("Riposte ! %s subit %d dégâts."), *E->DisplayName, RiposteDamage));
	}
	if (H->bDefending && !H->IsDead() && !E->IsDead() && H->HasItem(EHeroItem::SpikedShield))
	{
		const int32 SpikeDamage = H->Stats.Defense * 2;
		E->LoseHP(SpikeDamage);
		NotifyHit(Enemy.Get(), SpikeDamage, false, false);
		Log(FString::Printf(TEXT("%s se blesse sur tes pointes : %d dégâts."), *E->DisplayName, SpikeDamage));
	}

	After(StepDelay, [this]() { AfterEnemyAction(); });
}

void UCombatSubsystem::AfterEnemyAction()
{
	if (!HasValidParticipants())
	{
		Abort();
	}
	else if (GetHeroCombatant()->IsDead())
	{
		EndCombat(ECombatState::Defeat);
	}
	else if (GetEnemyCombatant()->IsDead())
	{
		// Vaincu par une riposte ou des pointes.
		if (ReviveEnemyOrWin())
		{
			After(StepDelay, [this]() { BeginHeroTurn(); });
		}
	}
	else
	{
		BeginHeroTurn();
	}
}

void UCombatSubsystem::EndCombat(ECombatState Result)
{
	if (!HasValidParticipants())
	{
		Abort();
		return;
	}
	bEnemyHeavyAttackPlanned = false;
	SetState(Result);

	UCombatantComponent* H = GetHeroCombatant();
	UCombatantComponent* E = GetEnemyCombatant();

	switch (Result)
	{
	case ECombatState::Victory:
	{
		Log(FString::Printf(TEXT("Victoire ! %s est vaincu. +%d XP"), *E->DisplayName, E->XPReward));
		const int32 Levels = H->GainXP(E->XPReward);
		PendingSkillChoices += Levels;
		++PendingItemChoices;
		if (H->HasItem(EHeroItem::HealingFlask))
		{
			H->Heal(H->Stats.MaxHP / 4);
		}
		if (Levels > 0)
		{
			Log(FString::Printf(TEXT("Niveau %d atteint ! Stats améliorées, PV restaurés."), H->Level));
		}
		After(1.5f, [this]()
		{
			bool bLevelCompleted = false;
			if (Enemy.IsValid())
			{
				bLevelCompleted = Enemy->bEndsLevel;
				Enemy->OnDefeated();
			}
			Finish(false);
			if (bLevelCompleted)
			{
				OnLevelCompleted.Broadcast();
			}
			else
			{
				OnRewardsAvailable.Broadcast();
			}
		});
		break;
	}
	case ECombatState::Defeat:
	{
		++DefeatCount;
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
	bStrikeActive = false;
	bEnemyHeavyAttackPlanned = false;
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
			FTimerDelegate::CreateWeakLambda(this, [Callback = MoveTemp(Callback)]()
			{
				// Copie locale : le callback peut relancer StepTimer, ce qui detruit ce delegate.
				const TFunction<void()> LocalCallback = Callback;
				LocalCallback();
			}),
			Seconds, false);
	}
}
