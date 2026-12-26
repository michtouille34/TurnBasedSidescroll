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
	 * Construit le niveau de demo au lancement. Desactive-le (dans un Blueprint
	 * enfant de ce GameMode) quand tu auras tes propres maps.
	 */
	UPROPERTY(EditAnywhere, Category = "Demo")
	bool bUseDemoLevel = true;

	/** Position du niveau de demo (en hauteur pour ne pas toucher le sol de la map de base). */
	UPROPERTY(EditAnywhere, Category = "Demo")
	FVector DemoLevelOrigin = FVector(0.f, 0.f, 2000.f);

private:
	ADemoLevelBuilder* GetOrSpawnDemoLevel();
};
