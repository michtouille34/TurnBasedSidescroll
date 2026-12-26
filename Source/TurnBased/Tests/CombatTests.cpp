// Tests automatiques : ils jouent de vrais combats dans un monde vide.
// Dans l'editeur : Tools > Session Frontend > Automation, filtre "TurnBased".

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Combat/HeroClasses.h"
#include "Combat/HeroItems.h"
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
	TestEqual("Un objet a choisir", Arena.Combat->GetPendingItemChoices(), 1);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassEffectsTest, "TurnBased.Classes.Effets", TestFlags)
bool FClassEffectsTest::RunTest(const FString&)
{
	{
		FCombatArena Arena;
		HeroClasses::Apply(Arena.H(), EHeroClass::Duelist);
		TestEqual("Duelliste : 35 PV", Arena.H().HP, 35);
		TestEqual("Coup parfait", Arena.H().GetStrikeMultiplier(true), 1.5f, 0.001f);
		TestEqual("Coup rate", Arena.H().GetStrikeMultiplier(false), 0.8f, 0.001f);
		HeroClasses::Apply(Arena.H(), EHeroClass::Guardian);
		TestTrue("Une seule classe par partie", Arena.H().HeroClass == EHeroClass::Duelist);
	}
	{
		FCombatArena Arena;
		HeroClasses::Apply(Arena.H(), EHeroClass::Guardian);
		TestEqual("Gardien : 50 PV", Arena.H().HP, 50);
		TestTrue("Riposte des le depart", Arena.H().HasSkill(EHeroSkill::Riposte));
	}
	{
		FCombatArena Arena;
		HeroClasses::Apply(Arena.H(), EHeroClass::Berserker);
		TestEqual("Pas de rage en pleine forme", Arena.H().GetRageMultiplier(), 1.f, 0.001f);
		Arena.H().HP = Arena.H().Stats.MaxHP / 2;
		TestEqual("Rage a la moitie des PV", Arena.H().GetRageMultiplier(), 1.375f, 0.001f);
		TestEqual("Garde faible", Arena.H().GetGuardPercent(), 30);
		Arena.H().Skills.Add(EHeroSkill::IronGuard);
		TestEqual("Garde de fer compense", Arena.H().GetGuardPercent(), 75);
	}
	return true;
}

namespace
{
	/** Joue les cinq combats de Niveau1 a la suite. TimingChance : part des appuis reussis. Renvoie le nombre de combats gagnes. */
	int32 PlayLevel(EHeroClass HeroClass, float TimingChance)
	{
		struct FFoe { int32 HP, Attack, Defense, XP; ECombatTrait Trait; bool bCheckpointBefore; };
		const FFoe Foes[] =
		{
			{ 30, 7, 1, 8, ECombatTrait::None, false },
			{ 45, 11, 2, 15, ECombatTrait::None, true },
			{ 27, 13, 0, 12, ECombatTrait::Evasive, false },
			{ 68, 15, 4, 30, ECombatTrait::Undying, true },
			{ 126, 17, 4, 60, ECombatTrait::Charger, false },
		};

		// Reglage de la difficulte sans recompiler : -FoeHP=1.3 -FoeAttack=1.2 -BossHP=1.5
		float HPScale = 1.f, AttackScale = 1.f, BossScale = 1.f;
		FParse::Value(FCommandLine::Get(), TEXT("FoeHP="), HPScale);
		FParse::Value(FCommandLine::Get(), TEXT("FoeAttack="), AttackScale);
		FParse::Value(FCommandLine::Get(), TEXT("BossHP="), BossScale);

		FCombatArena Arena;
		if (HeroClass != EHeroClass::None)
		{
			HeroClasses::Apply(Arena.H(), HeroClass);
		}
		Arena.Enemy->Destroy();

		int32 Wins = 0;
		for (const FFoe& Foe : Foes)
		{
			if (Foe.bCheckpointBefore)
			{
				Arena.H().RestoreFull();
			}
			Arena.Enemy = Arena.World->SpawnActor<AOverworldEnemy>(FVector(1500.f, 0.f, 55.f), FRotator::ZeroRotator);
			Arena.Enemy->PatrolDistance = 0.f;
			Arena.E().Stats.MaxHP = FMath::RoundToInt(Foe.HP * (Foe.Trait == ECombatTrait::Charger ? BossScale : HPScale));
			Arena.E().Stats.Attack = FMath::RoundToInt(Foe.Attack * AttackScale);
			Arena.E().Stats.Defense = Foe.Defense;
			Arena.E().XPReward = Foe.XP;
			Arena.E().Trait = Foe.Trait;
			Arena.E().RestoreFull();
			Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);

			bool bWasStriking = false;
			bool bWillPress = false;
			for (int32 Step = 0; Step < 20000 && Arena.Combat->IsInCombat(); ++Step)
			{
				if (Arena.Combat->GetState() == ECombatState::PlayerTurn)
				{
					// Joueur raisonnable : il pare les attaques lourdes et depense son energie.
					Arena.Combat->SubmitPlayerAction(
						Arena.Combat->IsEnemyPreparingHeavyAttack() ? ECombatAction::Defend
						: Arena.H().Energy >= Arena.Combat->GetPowerStrikeCost() ? ECombatAction::PowerStrike
						: ECombatAction::Attack);
				}
				if (Arena.Combat->IsStrikeActive() && !bWasStriking)
				{
					bWillPress = FMath::FRand() < TimingChance;
				}
				bWasStriking = Arena.Combat->IsStrikeActive();
				if (bWillPress && Arena.Combat->IsInTimingWindow())
				{
					Arena.Combat->SubmitTimedPress();
				}
				Arena.Tick();
			}
			if (Arena.Combat->IsInCombat() || Arena.Combat->GetDefeatCount() > 0)
			{
				return Wins;
			}
			++Wins;
			while (Arena.Combat->GetPendingSkillChoices() > 0)
			{
				Arena.H().Skills.AddUnique(HeroSkills::RollChoices(Arena.H().Skills, 1)[0]);
				Arena.Combat->ConsumeSkillChoice();
			}
			while (Arena.Combat->GetPendingItemChoices() > 0)
			{
				Arena.H().Items.AddUnique(HeroItems::RollChoices(Arena.H().Items, 1)[0]);
				Arena.Combat->ConsumeItemChoice();
			}
		}
		return Wins;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassBalanceTest, "TurnBased.Classes.NiveauComplet", TestFlags)
bool FClassBalanceTest::RunTest(const FString&)
{
	for (const HeroClasses::FInfo& Info : HeroClasses::GetAll())
	{
		TestEqual(FString::Printf(TEXT("%s : niveau fini avec un bon timing"), Info.Name), PlayLevel(Info.Class, 1.f), 5);
	}

	// Mesure d'equilibrage a la demande : -BalanceRuns=20 en ligne de commande.
	int32 Runs = 0;
	FParse::Value(FCommandLine::Get(), TEXT("BalanceRuns="), Runs);
	for (const EHeroClass Class : { EHeroClass::None, EHeroClass::Duelist, EHeroClass::Guardian, EHeroClass::Berserker })
	{
		for (const float Timing : { 0.f, 0.5f, 0.8f })
		{
			int32 Completed = 0;
			int32 Fights = 0;
			for (int32 Run = 0; Run < Runs; ++Run)
			{
				const int32 Wins = PlayLevel(Class, Timing);
				Fights += Wins;
				Completed += Wins == 5 ? 1 : 0;
			}
			if (Runs > 0)
			{
				UE_LOG(LogTemp, Display, TEXT("[Equilibre] %s, timing %.0f %% : %d/%d niveaux finis, %.1f combats gagnes"),
					Class == EHeroClass::None ? TEXT("Sans classe") : HeroClasses::GetName(Class), Timing * 100.f, Completed, Runs, static_cast<float>(Fights) / Runs);
			}
		}
	}
	return true;
}

namespace
{
	/** Combat contre un sac de PV (1000 PV, sans defense), heros a 100 d'attaque et 1000 PV. */
	struct FItemArena : FCombatArena
	{
		explicit FItemArena(std::initializer_list<EHeroItem> Items)
		{
			H().Items = TArray<EHeroItem>(Items);
			H().Stats.Attack = 100;
			H().Stats.Defense = 3;
			H().Stats.MaxHP = 1000;
			H().RestoreFull();
			E().Stats.MaxHP = 1000;
			E().Stats.Defense = 0;
			E().RestoreFull();
		}

		/** Avance jusqu'a l'etat voulu, avec un timing toujours reussi si demande. */
		bool AdvanceTo(ECombatState Target, bool bUseTiming)
		{
			for (int32 Step = 0; Step < 2000 && Combat->GetState() != Target; ++Step)
			{
				if (bUseTiming && Combat->IsInTimingWindow())
				{
					Combat->SubmitTimedPress();
				}
				Tick();
			}
			return Combat->GetState() == Target;
		}

		/** Joue une action et renvoie les PV perdus par l'ennemi avant son propre tour. */
		int32 Strike(ECombatAction Action, bool bUseTiming)
		{
			AdvanceTo(ECombatState::PlayerTurn, bUseTiming);
			const int32 Before = E().HP;
			Combat->SubmitPlayerAction(Action);
			for (int32 Step = 0; Step < 2000 && Combat->GetState() == ECombatState::Resolving && E().HP == Before; ++Step)
			{
				if (bUseTiming && Combat->IsInTimingWindow())
				{
					Combat->SubmitTimedPress();
				}
				Tick();
			}
			return Before - E().HP;
		}
	};

	bool IsBetween(int32 Value, int32 Min, int32 Max) { return Value >= Min && Value <= Max; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEffectsTest, "TurnBased.Objets.Effets", TestFlags)
bool FItemEffectsTest::RunTest(const FString&)
{
	{
		FItemArena Arena({ EHeroItem::PoisonDagger });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.Strike(ECombatAction::Attack, true);
		TestEqual("Dague : 3 de poison", Arena.E().Poison, 3);
		const int32 Before = Arena.E().HP;
		Arena.AdvanceTo(ECombatState::EnemyTurn, false);
		TestEqual("Le poison blesse", Before - Arena.E().HP, 3);
		TestEqual("Puis baisse de 1", Arena.E().Poison, 2);
	}
	{
		FItemArena Arena({ EHeroItem::PoisonDagger, EHeroItem::BlackVial });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		TestEqual("Fiole : poison au saut", Arena.E().Poison, 2);
		Arena.Strike(ECombatAction::Attack, true);
		const int32 Before = Arena.E().HP;
		Arena.AdvanceTo(ECombatState::EnemyTurn, false);
		TestEqual("Combo poison : 5 x 2", Before - Arena.E().HP, 10);
	}
	{
		// Le poison peut achever l'ennemi.
		FItemArena Arena({ EHeroItem::BlackVial });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.E().HP = 2;
		TestTrue("Le combat se termine", Arena.Fight(ECombatAction::Defend, false, []() {}));
		TestFalse("Vaincu par le poison", Arena.Enemy.IsValid());
	}
	{
		// ... et le mort-vivant s'en releve.
		FItemArena Arena({ EHeroItem::BlackVial });
		Arena.E().Trait = ECombatTrait::Undying;
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.E().HP = 2;
		Arena.Strike(ECombatAction::Defend, false);
		Arena.AdvanceTo(ECombatState::EnemyTurn, false);
		TestTrue("Le combat continue apres le poison", Arena.AdvanceTo(ECombatState::PlayerTurn, false));
		TestEqual("Mort-vivant releve", Arena.E().HP, 400);
	}
	{
		FItemArena Arena({ EHeroItem::SpikedShield });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		const int32 Before = Arena.E().HP;
		Arena.Combat->SubmitPlayerAction(ECombatAction::Defend);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		TestEqual("Pointes : 2 x Defense", Before - Arena.E().HP, 6);
	}
	{
		FItemArena Arena({ EHeroItem::CrackedAmulet });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		TestTrue("Amulette inactive en forme", IsBetween(Arena.Strike(ECombatAction::Attack, false), 99, 102));
		Arena.H().HP = 300;
		TestTrue("Amulette : +50 %", IsBetween(Arena.Strike(ECombatAction::Attack, false), 148, 153));
	}
	{
		FItemArena Arena({ EHeroItem::Metronome });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.Strike(ECombatAction::Attack, true);
		TestEqual("Metronome : +10 %", Arena.Combat->GetComboPercent(), 10);
		Arena.AdvanceTo(ECombatState::PlayerTurn, true);
		TestEqual("La parade continue la serie", Arena.Combat->GetComboPercent(), 20);
		Arena.Strike(ECombatAction::Attack, false);
		TestEqual("Rater remet a zero", Arena.Combat->GetComboPercent(), 0);
	}
	{
		FItemArena Arena({ EHeroItem::CounterGlove });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		Arena.H().Energy = 0;
		Arena.Strike(ECombatAction::Attack, false);
		Arena.AdvanceTo(ECombatState::PlayerTurn, true);
		TestEqual("Gant : 2 de la parade + 1 du tour", Arena.H().Energy, 3);
	}
	{
		FItemArena Arena({ EHeroItem::CoiledSpring });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.Strike(ECombatAction::Defend, false);
		TestTrue("Ressort : +60 %", IsBetween(Arena.Strike(ECombatAction::Attack, false), 158, 164));
		TestTrue("Un seul coup", IsBetween(Arena.Strike(ECombatAction::Attack, false), 99, 102));
	}
	{
		FItemArena Arena({ EHeroItem::ExecutionerAxe });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		Arena.E().HP = 340;
		TestTrue("Hache : +50 %", IsBetween(Arena.Strike(ECombatAction::Attack, false), 148, 153));
	}
	{
		FItemArena Arena({ EHeroItem::HealingFlask });
		Arena.E().XPReward = 1;
		Arena.H().HP = 100;
		Arena.E().HP = 1;
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.Fight(ECombatAction::Attack, false, []() {});
		TestEqual("Gourde : +25 % des PV", Arena.H().HP, 350);
	}
	{
		FItemArena Arena({ EHeroItem::IronBoots });
		Arena.Combat->StartCombat(Arena.Hero, Arena.Enemy.Get(), true);
		Arena.Strike(ECombatAction::Attack, false);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		TestEqual("Bottes : l'ennemi perd son premier tour", Arena.H().HP, 1000);
		Arena.Strike(ECombatAction::Attack, false);
		Arena.AdvanceTo(ECombatState::PlayerTurn, false);
		TestTrue("Mais pas le deuxieme", Arena.H().HP < 1000);
	}
	{
		TArray<EHeroItem> Owned;
		for (const HeroItems::FInfo& Info : HeroItems::GetAll())
		{
			TestEqual("Nombre de choix", HeroItems::RollChoices(Owned, 3).Num(), FMath::Min(3, HeroItems::GetAll().Num() - Owned.Num()));
			TestFalse("Jamais un objet deja acquis", HeroItems::RollChoices(Owned, 3).ContainsByPredicate([&](EHeroItem Item) { return Owned.Contains(Item); }));
			Owned.Add(Info.Item);
		}
		TestEqual("Plus rien a proposer", HeroItems::RollChoices(Owned, 3).Num(), 0);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
