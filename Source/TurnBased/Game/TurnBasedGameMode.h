#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TurnBasedGameMode.generated.h"

class ADemoLevelBuilder;

UCLASS()
class TURNBASED_API ATurnBasedGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATurnBasedGameMode();

	virtual AActor* FindPlayerStart_Implementation(AController* Player, const FString& IncomingName) override;

	/**
	 * Construit le niveau de demo au lancement, au lieu d'utiliser la map ouverte.
	 * Desactive par defaut : voir ADemoGameMode pour l'activer sur une map.
	 */
	UPROPERTY(EditAnywhere, Category = "Demo")
	bool bUseDemoLevel = false;

	/** Position du niveau de demo (en hauteur pour ne pas toucher le sol de la map de base). */
	UPROPERTY(EditAnywhere, Category = "Demo")
	FVector DemoLevelOrigin = FVector(0.f, 0.f, 2000.f);

private:
	ADemoLevelBuilder* GetOrSpawnDemoLevel();
};

/** A choisir dans World Settings > GameMode Override pour jouer le niveau de demo genere par code. */
UCLASS()
class TURNBASED_API ADemoGameMode : public ATurnBasedGameMode
{
	GENERATED_BODY()

public:
	ADemoGameMode() { bUseDemoLevel = true; }
};
