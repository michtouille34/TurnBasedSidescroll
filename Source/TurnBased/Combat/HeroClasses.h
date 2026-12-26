#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatTypes.h"

class UCombatantComponent;

/** Classes du heros : textes et bonus de depart. */
namespace HeroClasses
{
	struct FInfo
	{
		EHeroClass Class;
		const TCHAR* Name;
		const TCHAR* Description;
	};

	/** Les classes proposees au debut de la partie. */
	TURNBASED_API TConstArrayView<FInfo> GetAll();

	/** Nom affiche, vide si aucune classe. */
	TURNBASED_API const TCHAR* GetName(EHeroClass Class);

	/** Donne une classe au heros et le soigne. Sans effet s'il en a deja une. */
	TURNBASED_API void Apply(UCombatantComponent& Hero, EHeroClass Class);
}
