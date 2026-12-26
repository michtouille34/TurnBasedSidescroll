#include "Game/TurnBasedGameMode.h"

#include "EngineUtils.h"
#include "Game/DemoLevelBuilder.h"
#include "Game/TurnBasedPlayerController.h"
#include "Player/SideScrollerCharacter.h"

ATurnBasedGameMode::ATurnBasedGameMode()
{
	DefaultPawnClass = ASideScrollerCharacter::StaticClass();
	PlayerControllerClass = ATurnBasedPlayerController::StaticClass();
}

ADemoLevelBuilder* ATurnBasedGameMode::GetOrSpawnDemoLevel()
{
	for (TActorIterator<ADemoLevelBuilder> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return GetWorld()->SpawnActor<ADemoLevelBuilder>(DemoLevelOrigin, FRotator::ZeroRotator, Params);
}

AActor* ATurnBasedGameMode::FindPlayerStart_Implementation(AController* Player, const FString& IncomingName)
{
	if (bUseDemoLevel)
	{
		if (ADemoLevelBuilder* Demo = GetOrSpawnDemoLevel())
		{
			return Demo; // le builder sert de point d'apparition
		}
	}
	return Super::FindPlayerStart_Implementation(Player, IncomingName);
}
