#include "Combat/HeroSkills.h"

namespace
{
	const HeroSkills::FInfo AllSkills[] =
	{
		{ EHeroSkill::Vampirism,      TEXT("Vampirisme"),         TEXT("Tes coups te rendent 25 % des dégâts infligés.") },
		{ EHeroSkill::KeenEye,        TEXT("Œil vif"),            TEXT("La zone verte est 50 % plus large.") },
		{ EHeroSkill::CriticalStrike, TEXT("Frappe critique"),    TEXT("Tes coups parfaits font +60 % de dégâts au lieu de +25 %.") },
		{ EHeroSkill::Riposte,        TEXT("Riposte"),            TEXT("Chaque parade inflige un demi-coup à l'ennemi.") },
		{ EHeroSkill::Thrifty,        TEXT("Économe"),            TEXT("Le Coup puissant coûte 1 énergie de moins.") },
		{ EHeroSkill::IronGuard,      TEXT("Garde de fer"),       TEXT("Défendre bloque 75 % des dégâts au lieu de 50 %.") },
		{ EHeroSkill::SecondWind,     TEXT("Second souffle"),     TEXT("Une fois par combat, tu survis à un coup mortel avec 1 PV.") },
		{ EHeroSkill::HeavyLanding,   TEXT("Atterrissage lourd"), TEXT("Sauter sur un ennemi fait deux fois plus de dégâts.") },
	};
}

TConstArrayView<HeroSkills::FInfo> HeroSkills::GetAll()
{
	return AllSkills;
}

const HeroSkills::FInfo& HeroSkills::Get(EHeroSkill Skill)
{
	for (const FInfo& Info : AllSkills)
	{
		if (Info.Skill == Skill)
		{
			return Info;
		}
	}
	checkNoEntry();
	return AllSkills[0];
}

TArray<EHeroSkill> HeroSkills::RollChoices(const TArray<EHeroSkill>& Owned, int32 Count)
{
	TArray<EHeroSkill> Pool;
	for (const FInfo& Info : AllSkills)
	{
		if (!Owned.Contains(Info.Skill))
		{
			Pool.Add(Info.Skill);
		}
	}

	TArray<EHeroSkill> Choices;
	while (Choices.Num() < Count && Pool.Num() > 0)
	{
		const int32 Index = FMath::RandRange(0, Pool.Num() - 1);
		Choices.Add(Pool[Index]);
		Pool.RemoveAt(Index);
	}
	return Choices;
}
