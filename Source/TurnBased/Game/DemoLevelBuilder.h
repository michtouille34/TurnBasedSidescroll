#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatTypes.h"
#include "GameFramework/Actor.h"
#include "DemoLevelBuilder.generated.h"

class AOverworldEnemy;

/**
 * Construit un petit niveau de test au lancement (sol, plateformes, ennemis,
 * checkpoints) pour pouvoir jouer tout de suite sans creer de map.
 * Sert aussi de point d'apparition du joueur.
 */
UCLASS()
class TURNBASED_API ADemoLevelBuilder : public AActor
{
	GENERATED_BODY()

public:
	ADemoLevelBuilder();

	/** Cree tous les acteurs du niveau. Utilisable aussi dans l'editeur pour remplir une map. */
	UFUNCTION(BlueprintCallable, Category = "Demo")
	void BuildLevel();

protected:
	virtual void BeginPlay() override;

private:
	AActor* SpawnBlock(const FString& Label,float MinX, float MaxX, float TopZ, float Height, const FLinearColor& Color);
	AOverworldEnemy* SpawnEnemy(float X, float GroundZ, const FString& Name, const FLinearColor& Color,
		int32 HP, int32 Attack, int32 Defense, int32 Speed, int32 XP, float Patrol, float Scale = 1.f, bool bCanFlee = true,
		ECombatTrait Trait = ECombatTrait::None);
	void SpawnCheckpoint(const FString& Label, float X, float GroundZ);

	bool bBuilt = false;
};
