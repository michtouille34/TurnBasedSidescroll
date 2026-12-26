#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatTypes.h"

/** Textes et tirage des objets. Leurs effets sont dans UCombatSubsystem. */
namespace HeroItems
{
	struct FInfo
	{
		EHeroItem Item;
		const TCHAR* Name;
		const TCHAR* Description;
	};

	/** Tous les objets du jeu. */
	TURNBASED_API TConstArrayView<FInfo> GetAll();

	TURNBASED_API const FInfo& Get(EHeroItem Item);

	/** Tire au hasard jusqu'a Count objets differents que le heros n'a pas encore. */
	TURNBASED_API TArray<EHeroItem> RollChoices(const TArray<EHeroItem>& Owned, int32 Count);
}
