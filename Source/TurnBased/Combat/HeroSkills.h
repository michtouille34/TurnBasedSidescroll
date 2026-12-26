#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatTypes.h"

/** Textes et tirage des competences du heros. */
namespace HeroSkills
{
	struct FInfo
	{
		EHeroSkill Skill;
		const TCHAR* Name;
		const TCHAR* Description;
	};

	/** Toutes les competences du jeu. */
	TURNBASED_API TConstArrayView<FInfo> GetAll();

	TURNBASED_API const FInfo& Get(EHeroSkill Skill);

	/** Tire au hasard jusqu'a Count competences differentes que le heros n'a pas encore. */
	TURNBASED_API TArray<EHeroSkill> RollChoices(const TArray<EHeroSkill>& Owned, int32 Count);
}
