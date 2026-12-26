#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OverworldEnemy.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UCombatantComponent;
class UCombatFeedbackComponent;

/**
 * Ennemi qui patrouille dans le niveau. S'il touche le heros, un combat au
 * tour par tour demarre. Si le heros lui saute dessus, c'est le heros qui
 * attaque en premier (attaque surprise).
 */
UCLASS()
class TURNBASED_API AOverworldEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AOverworldEnemy();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UCombatantComponent* GetCombatant() const { return Combatant; }

	/** Appeles par le systeme de combat. */
	void EnterCombat(AActor* Opponent);
	void ExitCombat(float CooldownSeconds);
	void OnDefeated();

	/** Distance de patrouille de part et d'autre du point d'apparition. 0 = immobile. */
	UPROPERTY(EditAnywhere, Category = "Enemy")
	float PatrolDistance = 300.f;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	float PatrolSpeed = 150.f;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	FLinearColor Color = FLinearColor(0.85f, 0.1f, 0.1f);

	/** Vaincre cet ennemi termine le niveau et affiche l'ecran de victoire. */
	UPROPERTY(EditAnywhere, Category = "Enemy")
	bool bEndsLevel = false;

protected:
	virtual void BeginPlay() override;

private:
	void TryStartCombat();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Eye;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> ContactTrigger;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCombatantComponent> Combatant;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCombatFeedbackComponent> Feedback;

	float HomeX = 0.f;
	float PatrolDir = 1.f;
	float StuckTime = 0.f;
	bool bFrozen = false;
	float CooldownUntil = 0.f;
};
