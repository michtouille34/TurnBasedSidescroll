#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SideScrollerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;
class UCombatantComponent;
class UCombatFeedbackComponent;
struct FInputActionValue;

/**
 * Heros du jeu : deplacement en 2D (plan X/Z), double saut, camera de cote.
 * Pendant un combat, les controles de deplacement sont bloques.
 */
UCLASS()
class TURNBASED_API ASideScrollerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASideScrollerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	UCombatantComponent* GetCombatant() const { return Combatant; }

	bool IsInCombat() const { return bInCombat; }
	bool IsInvulnerable() const;

	/** Appeles par le systeme de combat. */
	void EnterCombat(AActor* Opponent);
	void ExitCombat(AActor* KnockbackFrom);

	/** Petit rebond quand on saute sur un ennemi. */
	void BounceOffEnemy();

	/** Secoue brievement la camera. Strength = amplitude de depart, en unites. */
	void ShakeCamera(float Strength);

	void SetCheckpoint(const FVector& Location);
	void RespawnAtCheckpoint();

	/** Si un de ces assets n'est pas renseigne, une version par defaut est creee au lancement. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Distance camera en exploration / en combat. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float ExploreArmLength = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CombatArmLength = 750.f;

	/** Si le joueur tombe de plus de cette hauteur sous son checkpoint, il y est renvoye. */
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	float FallRespawnZ = -1200.f;

	UPROPERTY(EditAnywhere, Category = "Gameplay")
	float InvulnerabilityAfterCombat = 1.5f;

protected:
	virtual void BeginPlay() override;

private:
	void EnsureDefaultInput();
	void Move(const FInputActionValue& Value);
	void StartJump();
	void StopJump();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Visor;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCombatantComponent> Combatant;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCombatFeedbackComponent> Feedback;

	float CameraShakeStrength = 0.f;
	bool bInCombat = false;
	float InvulnerableUntil = 0.f;
	FVector CheckpointLocation = FVector::ZeroVector;
};
