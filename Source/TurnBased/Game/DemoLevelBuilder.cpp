#include "Game/DemoLevelBuilder.h"

#include "Combat/CombatantComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Enemy/OverworldEnemy.h"
#include "Game/Checkpoint.h"
#include "Game/TBVisuals.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Profondeur (axe Y) des blocs : purement visuelle. */
	constexpr float BlockDepth = 400.f;

	const FLinearColor GroundColor(0.25f, 0.2f, 0.18f);
	const FLinearColor PlatformColor(0.45f, 0.4f, 0.35f);
	const FLinearColor WallColor(0.15f, 0.13f, 0.12f);
}

ADemoLevelBuilder::ADemoLevelBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TBVisuals::CubePath);
	if (Cube.Succeeded())
	{
		CubeMesh = Cube.Object;
	}
}

void ADemoLevelBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (!bBuilt)
	{
		bBuilt = true;
		BuildLevel();
	}
}

AActor* ADemoLevelBuilder::SpawnBlock(float MinX, float MaxX, float TopZ, float Height, const FLinearColor& Color)
{
	const FVector Base = GetActorLocation();
	const FVector Center(Base.X + (MinX + MaxX) * 0.5f, 0.f, Base.Z + TopZ - Height * 0.5f);
	const FVector Size(MaxX - MinX, BlockDepth, Height);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Center, FRotator::ZeroRotator, Params);
	if (!Block)
	{
		return nullptr;
	}
	Block->SetMobility(EComponentMobility::Movable);
	UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
	Mesh->SetStaticMesh(CubeMesh);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetActorScale3D(Size / 100.f); // le cube de base fait 100 unites
	TBVisuals::SetColor(Mesh, Color);
	return Block;
}

AOverworldEnemy* ADemoLevelBuilder::SpawnEnemy(float X, float GroundZ, const FString& Name, const FLinearColor& Color,
	int32 HP, int32 Attack, int32 Defense, int32 Speed, int32 XP, float Patrol, float Scale, bool bCanFlee)
{
	const FVector Base = GetActorLocation();
	const AOverworldEnemy* Defaults = GetDefault<AOverworldEnemy>();
	const float HalfHeight = Defaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() * Scale;
	const FTransform SpawnTransform(FRotator::ZeroRotator,
		FVector(Base.X + X, 0.f, Base.Z + GroundZ + HalfHeight + 5.f), FVector(Scale));

	AOverworldEnemy* Enemy = GetWorld()->SpawnActorDeferred<AOverworldEnemy>(AOverworldEnemy::StaticClass(), SpawnTransform,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Enemy)
	{
		return nullptr;
	}

	Enemy->Color = Color;
	Enemy->PatrolDistance = Patrol;
	UCombatantComponent* C = Enemy->GetCombatant();
	C->DisplayName = Name;
	C->Stats.MaxHP = HP;
	C->Stats.Attack = Attack;
	C->Stats.Defense = Defense;
	C->Stats.Speed = Speed;
	C->XPReward = XP;
	C->bCanFleeFrom = bCanFlee;

	Enemy->FinishSpawning(SpawnTransform);
	return Enemy;
}

void ADemoLevelBuilder::SpawnCheckpoint(float X, float GroundZ)
{
	const FVector Base = GetActorLocation();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<ACheckpoint>(FVector(Base.X + X, 0.f, Base.Z + GroundZ + 120.f), FRotator::ZeroRotator, Params);
}

void ADemoLevelBuilder::BuildLevel()
{
	if (!CubeMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("DemoLevelBuilder : cube introuvable, niveau non construit."));
		return;
	}

	// Coordonnees relatives a l'acteur (qui est aussi le point d'apparition, a ~140 au-dessus du sol).
	constexpr float G = -140.f;   // hauteur du sol
	constexpr float Thick = 200.f;

	// Murs aux extremites
	SpawnBlock(-1000.f, -900.f, G + 1500.f, 1700.f, WallColor);
	SpawnBlock(6300.f, 6400.f, G + 1500.f, 1700.f, WallColor);

	// Zone 1 : tutoriel
	SpawnBlock(-900.f, 1500.f, G, Thick, GroundColor);
	SpawnBlock(400.f, 700.f, G + 220.f, 40.f, PlatformColor);
	SpawnEnemy(1000.f, G, TEXT("Slime"), FLinearColor(0.2f, 0.8f, 0.2f), 20, 5, 1, 4, 8, 250.f);

	// Trou avec une petite plateforme au milieu
	SpawnBlock(1600.f, 1750.f, G + 120.f, 40.f, PlatformColor);

	// Zone 2
	SpawnBlock(1850.f, 3600.f, G, Thick, GroundColor);
	SpawnCheckpoint(2000.f, G);
	SpawnEnemy(2600.f, G, TEXT("Gobelin"), FLinearColor(0.55f, 0.75f, 0.1f), 30, 8, 2, 5, 15, 350.f);
	SpawnBlock(2750.f, 3050.f, G + 220.f, 40.f, PlatformColor);
	SpawnBlock(3100.f, 3450.f, G + 440.f, 40.f, PlatformColor);
	SpawnEnemy(3275.f, G + 440.f, TEXT("Chauve-souris"), FLinearColor(0.45f, 0.2f, 0.6f), 18, 9, 0, 9, 12, 80.f);

	// Zone 3 : plus haute, on y accede en sautant
	SpawnBlock(3600.f, 6300.f, G + 200.f, Thick + 200.f, GroundColor);
	SpawnCheckpoint(3800.f, G + 200.f);
	SpawnEnemy(4400.f, G + 200.f, TEXT("Squelette"), FLinearColor(0.9f, 0.9f, 0.85f), 45, 11, 4, 5, 30, 300.f);
	SpawnBlock(4800.f, 5100.f, G + 420.f, 40.f, PlatformColor);

	// Boss : on ne peut pas le fuir
	SpawnEnemy(5800.f, G + 200.f, TEXT("Golem"), FLinearColor(0.4f, 0.35f, 0.3f), 70, 12, 4, 3, 60, 150.f, 1.7f, false);
}
