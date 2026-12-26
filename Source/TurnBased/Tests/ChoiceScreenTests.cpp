// Teste les ecrans de choix dans le vrai jeu, avec de vraies touches clavier.
// Se lance seulement dans une partie : UnrealEditor-Cmd TurnBased.uproject -game -ExecCmds="Automation RunTests TurnBased.Ecrans;Quit"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CombatantComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Enemy/OverworldEnemy.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Player/SideScrollerCharacter.h"

namespace
{
	UWorld* GetPlayedWorld()
	{
		return GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	}

	UCombatantComponent* GetPlayedHero()
	{
		const UWorld* World = GetPlayedWorld();
		const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
		const ASideScrollerCharacter* Hero = Controller ? Cast<ASideScrollerCharacter>(Controller->GetPawn()) : nullptr;
		return Hero ? Hero->GetCombatant() : nullptr;
	}

	void PressKey(const FKey& Key)
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChoiceScreensTest, "TurnBased.Ecrans.Choix", EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FChoiceScreensTest::RunTest(const FString&)
{
	// Laisse a l'ecran de classe le temps d'accepter les touches.
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		if (!TestNotNull("Heros present", GetPlayedHero()))
		{
			return;
		}
		TestTrue("Jeu en pause pendant le choix de classe", GetPlayedWorld()->IsPaused());
		PressKey(EKeys::Two);
		TestTrue("Touche 2 : Gardien", GetPlayedHero()->HeroClass == EHeroClass::Guardian);
		TestFalse("Le jeu reprend", GetPlayedWorld()->IsPaused());

		// Vrai combat gagne d'avance, avec assez d'XP pour monter d'un niveau.
		AOverworldEnemy* Enemy = nullptr;
		for (TActorIterator<AOverworldEnemy> It(GetPlayedWorld()); It && !Enemy; ++It)
		{
			Enemy = It->bEndsLevel ? nullptr : *It;
		}
		if (TestNotNull("Ennemi present", Enemy))
		{
			Enemy->GetCombatant()->HP = 1;
			Enemy->GetCombatant()->Trait = ECombatTrait::None;
			Enemy->GetCombatant()->XPReward = 25;
			ASideScrollerCharacter* Hero = CastChecked<ASideScrollerCharacter>(GetPlayedHero()->GetOwner());
			TestTrue("Combat lance", GetPlayedWorld()->GetSubsystem<UCombatSubsystem>()->StartCombat(Hero, Enemy, true));
		}
	}, 1.5f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		if (!GetPlayedHero())
		{
			return;
		}
		TestTrue("Jeu en pause pendant le choix de competence", GetPlayedWorld()->IsPaused());
		// Entree valide la carte qui a le focus, comme la manette.
		PressKey(EKeys::Enter);
		TestEqual("Entree : competence de la premiere carte", GetPlayedHero()->Skills.Num(), 2);
		TestTrue("L'ecran de butin suit", GetPlayedWorld()->IsPaused());
		PressKey(EKeys::One);
		TestEqual("Touche trop rapide ignoree", GetPlayedHero()->Items.Num(), 0);
		if (FParse::Param(FCommandLine::Get(), TEXT("CaptureEcrans")))
		{
			GEngine->GameViewport->Exec(GetPlayedWorld(), TEXT("shot showui"), *GLog);
		}
	}, 4.f));

	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this]()
	{
		if (!GetPlayedHero())
		{
			return;
		}
		PressKey(EKeys::Three);
		TestEqual("Touche 3 : objet obtenu", GetPlayedHero()->Items.Num(), 1);
		TestFalse("Le jeu reprend", GetPlayedWorld()->IsPaused());
	}, 1.f));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
