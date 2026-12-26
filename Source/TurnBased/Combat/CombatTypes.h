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
