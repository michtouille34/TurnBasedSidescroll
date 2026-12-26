#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Combat/CombatTypes.h"
#include "CombatSubsystem.generated.h"

class ASideScrollerCharacter;
class AOverworldEnemy;
class UCombatantComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatLog, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCombatStateChanged, ECombatState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLevelCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRewardsAvailable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCombatHit, AActor*, Target, int32, Damage, bool, bTimed);

/**
 * Gere le deroulement d'un combat au tour par tour :
 * intro -> tour du joueur <-> tour de l'ennemi -> victoire / defaite / fuite.
 * Le combat a lieu sur place, dans le niveau : le monde continue de tourner
 * mais le heros et l'ennemi concernes sont immobilises.
 */
UCLASS()
class TURNBASED_API UCombatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Demarre un combat. bHeroFirstStrike = le heros a saute sur l'ennemi. */
	bool StartCombat(ASideScrollerCharacter* InHero, AOverworldEnemy* InEnemy, bool bHeroFirstStrike);

	/** Choix du joueur, ignore si ce n'est pas son tour. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SubmitPlayerAction(ECombatAction Action);

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsInCombat() const { return State != ECombatState::None; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	ECombatState GetState() const { return State; }

	UCombatantComponent* GetHeroCombatant() const;
	UCombatantComponent* GetEnemyCombatant() const;

	/** Vrai si l'ennemi a annonce une attaque lourde pour son prochain tour. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsEnemyPreparingHeavyAttack() const { return bEnemyHeavyAttackPlanned; }

	/** Cout de base en energie du coup puissant. */
	static constexpr int32 PowerStrikeCost = 4;

	/** Cout reel, competence Econome comprise. */
	int32 GetPowerStrikeCost() const;

	/** Competences gagnees en montant de niveau et pas encore choisies. */
	int32 GetPendingSkillChoices() const { return PendingSkillChoices; }
	void ConsumeSkillChoice() { PendingSkillChoices = FMath::Max(0, PendingSkillChoices - 1); }

	/** Objets a choisir : un par combat gagne. */
	int32 GetPendingItemChoices() const { return PendingItemChoices; }
	void ConsumeItemChoice() { PendingItemChoices = FMath::Max(0, PendingItemChoices - 1); }

	/** Metronome : bonus de degats actuel, en %. */
	int32 GetComboPercent() const;

	/** Poison ajoute par coup parfait (Dague) et par saut (Fiole). */
	static constexpr int32 DaggerPoison = 3;
	static constexpr int32 VialPoison = 2;

	/** Chance (en %) que l'ennemi prepare une attaque lourde a chaque tour. */
	static constexpr int32 HeavyAttackChance = 25;

	/** Multiplicateur d'attaque de l'attaque lourde. */
	static constexpr float HeavyAttackMultiplier = 1.5f;

	/** Insaisissable : chance (en %) d'esquiver un coup qui n'est pas parfait. */
	static constexpr int32 DodgeChance = 40;

	/** Colosse : un coup devastateur tous les N tours, et son multiplicateur. */
	static constexpr int32 ChargeInterval = 3;
	static constexpr float ChargeMultiplier = 2.25f;

	/** Appui du joueur pendant un coup. Un seul essai par coup : trop tot = rate. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SubmitTimedPress();

	/** Vrai pendant l'elan d'un coup, jusqu'a l'impact. */
	bool IsStrikeActive() const { return bStrikeActive; }

	/** Avancement de l'elan : 0 = debut, 1 = impact. */
	float GetStrikeProgress() const;

	/** Vrai si un appui maintenant serait reussi. */
	bool IsInTimingWindow() const;

	/** Avancement (0-1) a partir duquel l'appui est reussi. */
	float GetTimingWindowStart() const;

	/** Acteur en train de porter un coup, ou nullptr. */
	const AActor* GetStrikeAttacker() const;

	bool WasTimingAttempted() const { return bTimingAttempted; }
	bool WasTimingSuccessful() const { return bTimingSuccess; }

	/** Duree (en secondes) avant l'impact pendant laquelle l'appui est reussi. */
	static constexpr float TimingWindow = 0.3f;
	static constexpr float KeenEyeTimingWindow = 0.45f;

	/** Degats subis avec une parade. */
	static constexpr float ParryMultiplier = 0.5f;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatLog OnCombatLog;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatStateChanged OnStateChanged;

	/** Un coup vient d'aboutir. Damage = 0 : esquive. bTimed = coup parfait ou parade. */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatHit OnHit;

	/** L'ennemi qui termine le niveau vient d'etre vaincu (le combat est deja ferme). */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnLevelCompleted OnLevelCompleted;

	/** Combat gagne (et deja ferme) : des competences ou des objets sont a choisir. */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnRewardsAvailable OnRewardsAvailable;

	/** Compteurs depuis le debut du niveau, pour l'ecran de victoire. */
	int32 GetPerfectHitCount() const { return PerfectHitCount; }
	int32 GetParryCount() const { return ParryCount; }
	int32 GetDefeatCount() const { return DefeatCount; }

private:
	/** Declenche tous les effets d'un impact (flash, secousse, chiffre de degats). */
	void NotifyHit(AActor* Target, int32 Damage, bool bHeavy, bool bTimed);

	float GetTimingWindow() const;
	bool HeroHasSkill(EHeroSkill Skill) const;

	/** Bonus de degats du heros valables pour tous ses coups (rage, amulette, metronome, hache). */
	float GetHeroDamageMultiplier() const;

	/** Metronome : enchaine ou remet a zero la serie. */
	void UpdateCombo(bool bTimed) { ComboCount = bTimed ? ComboCount + 1 : 0; }

	/** L'ennemi vient de tomber a 0 PV : il se releve ou le combat est gagne. Renvoie vrai s'il se releve. */
	bool ReviveEnemyOrWin();

	void SetState(ECombatState NewState);
	void Log(const FString& Message);
	void After(float Seconds, TFunction<void()> Callback);
	bool HasValidParticipants() const;
	void Abort();

	void BeginHeroTurn();
	/** Effets de debut de tour (poison), puis action de l'ennemi. */
	void BeginEnemyTurn();
	void PerformEnemyAction();
	void AfterHeroAction();

	/** Lance l'elan d'un coup, puis appelle OnImpact(appui reussi ?) a l'impact. */
	void BeginStrike(float Windup, TFunction<void(bool)> OnImpact);
	void ResolveHeroStrike(bool bPowerStrike, bool bPerfect);
	void ResolveEnemyStrike(bool bHeavyAttack, bool bParry);
	void AfterEnemyAction();
	void EndCombat(ECombatState Result);
	void Finish(bool bKnockbackHero);

	TWeakObjectPtr<ASideScrollerCharacter> Hero;
	TWeakObjectPtr<AOverworldEnemy> Enemy;
	ECombatState State = ECombatState::None;
	bool bEnemyHeavyAttackPlanned = false;
	int32 HeroTurnCount = 0;

	// Etats d'objets, remis a zero a chaque combat.
	int32 ComboCount = 0;
	bool bSpringLoaded = false;
	bool bEnemyStunned = false;

	int32 PendingSkillChoices = 0;
	int32 PendingItemChoices = 0;
	int32 PerfectHitCount = 0;
	int32 ParryCount = 0;
	int32 DefeatCount = 0;

	bool bStrikeActive = false;
	bool bTimingAttempted = false;
	bool bTimingSuccess = false;
	float StrikeStartTime = 0.f;
	float StrikeWindup = 0.f;

	FTimerHandle StepTimer;
};
