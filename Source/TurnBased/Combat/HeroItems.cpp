#include "Combat/HeroItems.h"

namespace
{
	const HeroItems::FInfo AllItems[] =
	{
		{ EHeroItem::PoisonDagger,   TEXT("Dague empoisonnée"), TEXT("Un coup parfait ajoute 3 de poison. Le poison blesse à chaque tour, puis baisse de 1.") },
		{ EHeroItem::BlackVial,      TEXT("Fiole noire"),       TEXT("Sauter sur un ennemi ajoute 2 de poison. Le poison fait double dégât.") },
		{ EHeroItem::SpikedShield,   TEXT("Bouclier à pointes"), TEXT("Être frappé en défense renvoie 2 fois ta Défense en dégâts.") },
		{ EHeroItem::CrackedAmulet,  TEXT("Amulette fêlée"),    TEXT("+50 % de dégâts quand tu as moins de 40 % de tes PV.") },
		{ EHeroItem::Metronome,      TEXT("Métronome"),         TEXT("Chaque coup parfait ou parade à la suite : +10 % de dégâts (max +50 %). Rater remet à zéro.") },
		{ EHeroItem::CounterGlove,   TEXT("Gant du contre"),    TEXT("Chaque parade te rend 2 points d'énergie.") },
		{ EHeroItem::CoiledSpring,   TEXT("Ressort comprimé"),  TEXT("Après avoir défendu, ton prochain coup fait +60 % de dégâts.") },
		{ EHeroItem::ExecutionerAxe, TEXT("Hache du bourreau"), TEXT("+50 % de dégâts contre un ennemi sous 35 % de ses PV.") },
		{ EHeroItem::HealingFlask,   TEXT("Gourde de soin"),    TEXT("Chaque victoire te rend 25 % de tes PV.") },
		{ EHeroItem::IronBoots,      TEXT("Bottes ferrées"),    TEXT("Sauter sur un ennemi l'assomme : il perd son premier tour.") },
	};
}

TConstArrayView<HeroItems::FInfo> HeroItems::GetAll()
{
	return AllItems;
}

const HeroItems::FInfo& HeroItems::Get(EHeroItem Item)
{
	for (const FInfo& Info : AllItems)
	{
		if (Info.Item == Item)
		{
			return Info;
		}
	}
	checkNoEntry();
	return AllItems[0];
}

TArray<EHeroItem> HeroItems::RollChoices(const TArray<EHeroItem>& Owned, int32 Count)
{
	TArray<EHeroItem> Pool;
	for (const FInfo& Info : AllItems)
	{
		if (!Owned.Contains(Info.Item))
		{
			Pool.Add(Info.Item);
		}
	}

	TArray<EHeroItem> Choices;
	while (Choices.Num() < Count && Pool.Num() > 0)
	{
		const int32 Index = FMath::RandRange(0, Pool.Num() - 1);
		Choices.Add(Pool[Index]);
		Pool.RemoveAt(Index);
	}
	return Choices;
}
