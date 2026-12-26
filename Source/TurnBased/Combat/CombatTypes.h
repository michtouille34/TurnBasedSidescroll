#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.generated.h"

/** Actions que le joueur peut choisir pendant son tour. */
UENUM(BlueprintType)
enum class ECombatAction : uint8
{
	Attack,
	PowerStrike,
	Defend,
	Flee
};

/** Etat du combat en cours. None = pas de combat (exploration). */
UENUM(BlueprintType)
enum class ECombatState : uint8
{
	None,
	Intro,
	PlayerTurn,
	Resolving,
	EnemyTurn,
	Victory,
	Defeat,
	Fled
};

/** Particularite d'un ennemi en combat. */
UENUM(BlueprintType)
enum class ECombatTrait : uint8
{
	None    UMETA(DisplayName = "Aucune"),
	/** Esquive souvent les coups, sauf les coups parfaits. */
	Evasive UMETA(DisplayName = "Insaisissable"),
	/** Se releve une fois apres avoir ete vaincu. */
	Undying UMETA(DisplayName = "Mort-vivant"),
	/** Pas d'attaque lourde au hasard, mais un coup devastateur a rythme fixe. */
	Charger UMETA(DisplayName = "Colosse")
};

/** Classe choisie au debut de la partie. Textes et bonus dans HeroClasses.cpp. */
UENUM(BlueprintType)
enum class EHeroClass : uint8
{
	None      UMETA(DisplayName = "Aucune"),
	Duelist   UMETA(DisplayName = "Duelliste"),
	Guardian  UMETA(DisplayName = "Gardien"),
	Berserker UMETA(DisplayName = "Berserker")
};

/** Competences passives que le heros peut choisir en montant de niveau. Textes dans HeroSkills.cpp. */
UENUM(BlueprintType)
enum class EHeroSkill : uint8
{
	Vampirism,
	KeenEye,
	CriticalStrike,
	Riposte,
	Thrifty,
	IronGuard,
	SecondWind,
	HeavyLanding
};

/** Objets trouves apres un combat. Textes dans HeroItems.cpp. */
UENUM(BlueprintType)
enum class EHeroItem : uint8
{
	PoisonDagger,
	BlackVial,
	SpikedShield,
	CrackedAmulet,
	Metronome,
	CounterGlove,
	CoiledSpring,
	ExecutionerAxe,
	HealingFlask,
	IronBoots
};

/** Statistiques de base d'un combattant. */
USTRUCT(BlueprintType)
struct FCombatStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "1"))
	int32 MaxHP = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
	int32 MaxEnergy = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
	int32 Attack = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
	int32 Defense = 2;

	/** Influence les chances de fuite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
	int32 Speed = 5;
};
