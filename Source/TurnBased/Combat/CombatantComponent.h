#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatTypes.h"
#include "CombatantComponent.generated.h"

/**
 * Donne a un acteur (joueur ou ennemi) tout ce qu'il faut pour participer
 * a un combat au tour par tour : PV, energie, stats, niveau et XP.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class TURNBASED_API UCombatantComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatantComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	FString DisplayName = TEXT("Combattant");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	FCombatStats Stats;

	/** XP donnee au joueur quand ce combattant est vaincu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int32 XPReward = 10;

	/** Les boss peuvent interdire la fuite. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bCanFleeFrom = true;

	/** Particularite de cet ennemi (sans effet sur le heros). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	ECombatTrait Trait = ECombatTrait::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 HP = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 Energy = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 Level = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 XP = 0;

	/** Reduit les degats recus (voir GetGuardPercent) jusqu'au prochain tour du combattant. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bDefending = false;

	/**
	 * Applique des degats bruts (la defense est soustraite ici). Renvoie les degats reellement subis.
	 * Multiplier s'applique apres la defense et la garde (coup parfait, parade...).
	 */
	int32 ReceiveDamage(int32 RawDamage, float Multiplier = 1.f);

	bool IsDead() const { return HP <= 0; }
	void RestoreFull();

	/** Classe du heros, donnee par HeroClasses::Apply. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	EHeroClass HeroClass = EHeroClass::None;

	/** Multiplicateur de tous les degats infliges : rage du Berserker, selon ses PV perdus. */
	float GetRageMultiplier() const;

	/** Multiplicateur d'un coup du heros selon son timing (classe et competences comprises). */
	float GetStrikeMultiplier(bool bPerfect) const;

	/** Part des degats bloquee en defense, en %. */
	int32 GetGuardPercent() const;

	/** Competences choisies par le heros. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TArray<EHeroSkill> Skills;

	bool HasSkill(EHeroSkill Skill) const { return Skills.Contains(Skill); }

	/** Objets trouves par le heros. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TArray<EHeroItem> Items;

	bool HasItem(EHeroItem Item) const { return Items.Contains(Item); }

	/** Poison subi : blesse au debut de chaque tour de ce combattant, puis baisse de 1. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	int32 Poison = 0;

	/** Degats qui ignorent la defense et la garde (poison, pointes). */
	void LoseHP(int32 Amount) { HP = FMath::Max(0, HP - Amount); }

	/** Remet a zero ce qui ne dure qu'un combat. */
	void BeginCombat();

	/** Rend des PV sans depasser le maximum. Renvoie les PV reellement rendus. */
	int32 Heal(int32 Amount);

	/** Second souffle : vrai si la competence peut encore sauver le heros dans ce combat. */
	bool IsSecondWindReady() const { return HasSkill(EHeroSkill::SecondWind) && !bSecondWindUsed; }

	/** Mort-vivant : se releve une seule fois avec une partie de ses PV. Renvoie vrai s'il s'est releve. */
	bool TryRevive();
	bool SpendEnergy(int32 Amount);
	void AddEnergy(int32 Amount);

	int32 XPToNextLevel() const { return Level * 20; }

	/** Ajoute de l'XP. Renvoie le nombre de niveaux gagnes. */
	int32 GainXP(int32 Amount);

protected:
	virtual void BeginPlay() override;

private:
	bool bReviveUsed = false;
	bool bSecondWindUsed = false;
};
