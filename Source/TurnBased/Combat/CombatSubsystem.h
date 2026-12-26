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

	/** Cout en energie du coup puissant. */
	static constexpr int32 PowerStrikeCost = 4;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatLog OnCombatLog;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCombatStateChanged OnStateChanged;

private:
	void SetState(ECombatState NewState);
	void Log(const FString& Message);
	void After(float Seconds, TFunction<void()> Callback);
	bool HasValidParticipants() const;
	void Abort();

	void BeginHeroTurn();
	void BeginEnemyTurn();
	void AfterHeroAction();
	void EndCombat(ECombatState Result);
	void Finish(bool bKnockbackHero);

	TWeakObjectPtr<ASideScrollerCharacter> Hero;
	TWeakObjectPtr<AOverworldEnemy> Enemy;
	ECombatState State = ECombatState::None;
	FTimerHandle StepTimer;
};
