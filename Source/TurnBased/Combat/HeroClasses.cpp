#include "Combat/HeroClasses.h"

#include "Combat/CombatantComponent.h"

namespace
{
	// Les effets permanents (coups parfaits, rage, garde) sont dans UCombatantComponent.
	const HeroClasses::FInfo AllClasses[] =
	{
		{ EHeroClass::Duelist,   TEXT("Duelliste"), TEXT("Coups parfaits : +25 % de dégâts en plus.\nCoups ratés : -20 %.\n-5 PV") },
		{ EHeroClass::Guardian,  TEXT("Gardien"),   TEXT("Commence avec Riposte : tes parades blessent l'ennemi.\n+10 PV, -2 en attaque") },
		{ EHeroClass::Berserker, TEXT("Berserker"), TEXT("Plus tu es blessé, plus tu frappes fort (jusqu'à +75 %).\nDéfendre ne bloque que 30 %.") },
	};
}

TConstArrayView<HeroClasses::FInfo> HeroClasses::GetAll()
{
	return AllClasses;
}

const TCHAR* HeroClasses::GetName(EHeroClass Class)
{
	for (const FInfo& Info : AllClasses)
	{
		if (Info.Class == Class)
		{
			return Info.Name;
		}
	}
	return TEXT("");
}

void HeroClasses::Apply(UCombatantComponent& Hero, EHeroClass Class)
{
	if (Hero.HeroClass != EHeroClass::None)
	{
		return;
	}
	Hero.HeroClass = Class;

	switch (Class)
	{
	case EHeroClass::Duelist:
		Hero.Stats.MaxHP -= 5;
		break;
	case EHeroClass::Guardian:
		Hero.Stats.MaxHP += 10;
		Hero.Stats.Attack -= 2;
		Hero.Skills.AddUnique(EHeroSkill::Riposte);
		break;
	default:
		break;
	}
	Hero.RestoreFull();
}
