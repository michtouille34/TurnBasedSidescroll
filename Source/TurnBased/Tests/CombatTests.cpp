// Tests automatiques : ils jouent de vrais combats dans un monde vide.
// Dans l'editeur : Tools > Session Frontend > Automation, filtre "TurnBased".

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroSkills.h"
#include "Enemy/OverworldEnemy.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/LevelBlock.h"
#include "Player/SideScrollerCharacter.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	/** Monde de jeu minimal avec un sol, un heros et un ennemi hors de portee l'un de l'autre. */
	struct FCombatArena
	{
		TStrongObjectPtr<UGameInstance> GameInstance;
		UWorld* World = nullptr;
		UCombatSubsystem* Combat = nullptr;
		ASideScrollerCharacter* Hero = nullptr;
		TWeakObjectPtr<AOverworldEnemy> Enemy;

		FCombatArena()
		{
			// La GameInstance cree son monde ; le GameMode en a besoin.
			GameInstance.Reset(NewObject<UGameInstance>(GEngine));
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			const FURL URL;
			World->SetGameMode(URL);
			World->InitializeActorsForPlay(URL);
			World->BeginPlay();

			ALevelBlock* Floor = World->SpawnActor<ALevelBlock>(FVector(0.f, 0.f, -100.f), FRotator::ZeroRotator);
			Floor->Size = FVector(10000.f, 400.f, 200.f);
			Floor->RerunConstructionScripts();

			Combat = World->GetSubsystem<UCombatSubsystem>();
			Hero = World->SpawnActor<ASideScrollerCharacter>(FVector(0.f, 0.f, 95.f), FRotator::ZeroRotator);
			Enemy = World->SpawnActor<AOverworldEnemy>(FVector(1500.f, 0.f, 55.f), FRotator::ZeroRotator);
			Enemy->PatrolDistance = 0.f;
		}

		~FCombatArena()
		{
			World->EndPlay(EEndPlayReason::Quit);
			GameInstance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		UCombatantComponent& H() const { return *Hero->GetCombatant(); }
		UCombatantComponent& E() const { return *Enemy->GetCombatant(); }

		void Tick()
		{
			++GFrameCounter; // le TimerManager n'avance qu'une fois par frame
			World->Tick(LEVELTICK_All, 0.05f);
		}

		/** Joue le combat jusqu'au bout. OnStep est appele a chaque pas. Renvoie faux si le combat ne finit pas. */
		bool Fight(ECombatAction Action, bool bUseTiming, TFunctionRef<void()> OnStep, int32 MaxSteps = 6000)
		{
			for (int32 Step = 0; Step < MaxSteps && Combat->IsInCombat(); ++Step)
			{
				if (Combat->GetState() == ECombatState::PlayerTurn)
				{
					Combat->SubmitPlayerAction(Action);
				}
				if (bUseTiming && Combat->IsInTimingWindow())
				{
					Combat->SubmitTimedPress();
				}
				Tick();
				OnStep();
			}
			return !Combat->IsInCombat();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVictoryTest, "TurnBased.Combat.VictoireEtNiveau", TestFlags)
bool FCombatVictoryTest::RunTest(const FString&)
{
	FCombatArena Arena;
	Arena.E().XPReward = 25; // assez pour le niveau 2
	TestTrue("Le combat demarre", Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true));
	TestTrue("Le combat se termine", Arena.Fight(ECombatAction::Attack, false, []() {}));
	TestFalse("L'ennemi a disparu", Arena.Enemy.IsValid());
	TestEqual("Niveau 2", Arena.H().Level, 2);
	TestEqual("Une competence a choisir", Arena.Combat->GetPendingSkillChoices(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatDefeatTest, "TurnBased.Combat.Defaite", TestFlags)
bool FCombatDefeatTest::RunTest(const FString&)
{
	FCombatArena Arena;
	Arena.E().Stats.Attack = 500;
	Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), false);
	TestTrue("Le combat se termine", Arena.Fight(ECombatAction::Attack, false, []() {}));
	TestTrue("L'ennemi est toujours la", Arena.Enemy.IsValid());
	TestEqual("Un K.O. compte", Arena.Combat->GetDefeatCount(), 1);
	TestEqual("Heros soigne au checkpoint", Arena.H().HP, Arena.H().Stats.MaxHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatUndyingTest, "TurnBased.Combat.MortVivant", TestFlags)
bool FCombatUndyingTest::RunTest(const FString&)
{
	FCombatArena Arena;
	Arena.E().Trait = ECombatTrait::Undying;
	Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);

	int32 Revivals = 0;
	int32 LastHP = Arena.E().HP;
	const bool bEnded = Arena.Fight(ECombatAction::PowerStrike, false, [&]()
	{
		if (Arena.Combat->GetState() == ECombatState::PlayerTurn && Arena.H().Energy < 4)
		{
			Arena.H().RestoreFull();
		}
		if (Arena.Enemy.IsValid())
		{
			Revivals += (LastHP == 0 && Arena.E().HP > 0) ? 1 : 0;
			LastHP = Arena.E().HP;
		}
	});
	TestTrue("Le combat se termine", bEnded);
	TestEqual("Se releve exactement une fois", Revivals, 1);
	TestFalse("Vaincu ensuite", Arena.Enemy.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatChargerTest, "TurnBased.Combat.Colosse", TestFlags)
bool FCombatChargerTest::RunTest(const FString&)
{
	FCombatArena Arena;
	Arena.E().Trait = ECombatTrait::Charger;
	Arena.H().Stats.MaxHP = 100000;
	Arena.H().RestoreFull();
	Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);

	TArray<bool> Announced;
	for (int32 Step = 0; Step < 6000 && Announced.Num() < 6; ++Step)
	{
		if (Arena.Combat->GetState() == ECombatState::PlayerTurn)
		{
			Announced.Add(Arena.Combat->IsEnemyPreparingHeavyAttack());
			Arena.Combat->SubmitPlayerAction(ECombatAction::Defend);
		}
		Arena.Tick();
	}
	const TArray<bool> Expected = { false, true, false, false, true, false };
	TestTrue("Charge annoncee aux tours 2 et 5 seulement", Announced == Expected);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatEvasiveTest, "TurnBased.Combat.Insaisissable", TestFlags)
bool FCombatEvasiveTest::RunTest(const FString&)
{
	// Avec le bon timing, chaque coup touche. Sans timing, certains sont esquives.
	for (const bool bUseTiming : { true, false })
	{
		FCombatArena Arena;
		Arena.E().Trait = ECombatTrait::Evasive;
		Arena.E().Stats.MaxHP = 100000;
		Arena.E().RestoreFull();
		Arena.H().Stats.MaxHP = 100000;
		Arena.H().RestoreFull();
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);

		int32 Turns = 0;
		int32 Hits = 0;
		int32 HPAtTurnStart = 0;
		for (int32 Step = 0; Step < 20000 && Turns <= 40; ++Step)
		{
			if (Arena.Combat->GetState() == ECombatState::PlayerTurn)
			{
				Hits += (Turns > 0 && Arena.E().HP < HPAtTurnStart) ? 1 : 0;
				HPAtTurnStart = Arena.E().HP;
				++Turns;
				Arena.Combat->SubmitPlayerAction(ECombatAction::Attack);
			}
			if (bUseTiming && Arena.Combat->IsInTimingWindow())
			{
				Arena.Combat->SubmitTimedPress();
			}
			Arena.Tick();
		}
		if (bUseTiming)
		{
			TestEqual("40 coups parfaits touchent", Hits, 40);
			TestTrue("Parades comptees", Arena.Combat->GetParryCount() > 0);
		}
		else
		{
			TestTrue("Certains coups sont esquives, pas tous", Hits > 0 && Hits < 40);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillEffectsTest, "TurnBased.Competences.Effets", TestFlags)
bool FSkillEffectsTest::RunTest(const FString&)
{
	{
		FCombatArena Arena;
		Arena.H().Stats.Defense = 0;
		Arena.H().bDefending = true;
		TestEqual("Garde normale : 50 %", Arena.H().ReceiveDamage(20), 10);
		Arena.H().Skills.Add(EHeroSkill::IronGuard);
		TestEqual("Garde de fer : 75 %", Arena.H().ReceiveDamage(20), 5);
	}
	{
		FCombatArena Arena;
		Arena.H().Skills.Add(EHeroSkill::SecondWind);
		Arena.H().BeginCombat();
		Arena.H().ReceiveDamage(1000);
		TestEqual("Second souffle : 1 PV", Arena.H().HP, 1);
		Arena.H().ReceiveDamage(1000);
		TestTrue("Une seule fois par combat", Arena.H().IsDead());
	}
	{
		FCombatArena Arena;
		Arena.H().Skills.Add(EHeroSkill::Thrifty);
		Arena.H().Skills.Add(EHeroSkill::HeavyLanding);
		Arena.E().Stats.MaxHP = 1000;
		Arena.E().RestoreFull();
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		TestEqual("Econome", Arena.Combat->GetPowerStrikeCost(), 3);
		TestEqual("Atterrissage lourd", 1000 - Arena.E().HP, (Arena.H().Stats.Attack - Arena.E().Stats.Defense) * 2);
	}
	{
		// Degats bruts entre 99 et 102 : x1.25 donne 128 au plus, x1.6 donne 158 au moins.
		FCombatArena Arena;
		Arena.H().Skills.Add(EHeroSkill::CriticalStrike);
		Arena.H().Skills.Add(EHeroSkill::KeenEye);
		Arena.H().Stats.Attack = 100;
		Arena.E().Stats.Defense = 0;
		Arena.E().Stats.MaxHP = 1000;
		Arena.E().RestoreFull();
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), false);
		const int32 HPBefore = Arena.E().HP;
		float WindowStart = 1.f;
		for (int32 Step = 0; Step < 2000 && Arena.E().HP == HPBefore; ++Step)
		{
			if (Arena.Combat->GetState() == ECombatState::PlayerTurn)
			{
				Arena.Combat->SubmitPlayerAction(ECombatAction::Attack);
				WindowStart = Arena.Combat->GetTimingWindowStart();
			}
			if (Arena.Combat->GetStrikeAttacker() == Arena.Hero && Arena.Combat->IsInTimingWindow())
			{
				Arena.Combat->SubmitTimedPress();
			}
			Arena.Tick();
		}
		const int32 Damage = HPBefore - Arena.E().HP;
		TestTrue("Frappe critique : +60 %", Damage >= 158 && Damage <= 164);
		TestEqual("Oeil vif : zone de 0,45 s sur 1,2 s", WindowStart, 1.f - 0.45f / 1.2f, 0.001f);
	}
	{
		// Le heros ne fait que se defendre et parer : seule la riposte peut tuer.
		FCombatArena Arena;
		Arena.H().Skills.Add(EHeroSkill::Riposte);
		Arena.H().Skills.Add(EHeroSkill::KeenEye);
		Arena.H().Stats.MaxHP = 100000;
		Arena.H().RestoreFull();
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), false);
		TestTrue("Le combat se termine", Arena.Fight(ECombatAction::Defend, true, []() {}));
		TestFalse("Riposte mortelle : ennemi vaincu", Arena.Enemy.IsValid());
	}
	{
		// Un coup normal rend des PV, sans depasser le maximum.
		FCombatArena Arena;
		Arena.H().Skills.Add(EHeroSkill::Vampirism);
		Arena.E().Stats.MaxHP = 1000;
		Arena.E().RestoreFull();
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.H().HP = 10;
		for (int32 Step = 0; Step < 200 && Arena.Combat->GetState() != ECombatState::EnemyTurn; ++Step)
		{
			if (Arena.Combat->GetState() == ECombatState::PlayerTurn)
			{
				Arena.Combat->SubmitPlayerAction(ECombatAction::PowerStrike);
			}
			Arena.Tick();
		}
		TestTrue("Vampirisme soigne", Arena.H().HP > 10);
		TestTrue("Sans depasser le maximum", Arena.H().Heal(100000) > 0 && Arena.H().HP == Arena.H().Stats.MaxHP);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillRollTest, "TurnBased.Competences.Tirage", TestFlags)
bool FSkillRollTest::RunTest(const FString&)
{
	TArray<EHeroSkill> Owned;
	const int32 Total = HeroSkills::GetAll().Num();
	while (Owned.Num() < Total)
	{
		const TArray<EHeroSkill> Choices = HeroSkills::RollChoices(Owned, 3);
		TestEqual("Nombre de choix", Choices.Num(), FMath::Min(3, Total - Owned.Num()));
		TestEqual("Choix tous differents", TSet<EHeroSkill>(Choices).Num(), Choices.Num());
		for (const EHeroSkill Choice : Choices)
		{
			TestFalse("Jamais une competence deja acquise", Owned.Contains(Choice));
		}
		if (Choices.Num() == 0)
		{
			break;
		}
		Owned.Add(Choices[0]);
	}
	TestEqual("Plus rien a proposer", HeroSkills::RollChoices(Owned, 3).Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
