#include "Game/LevelBlock.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Game/TBVisuals.h"
#include "UObject/ConstructorHelpers.h"

ALevelBlock::ALevelBlock()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TBVisuals::CubePath);
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ALevelBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Mesh->SetRelativeScale3D(Size / 100.f); // le cube de base fait 100 unites
	TBVisuals::SetColor(Mesh, Color);
}

void ALevelBlock::BeginPlay()
{
	Super::BeginPlay();
	TBVisuals::SetColor(Mesh, Color);
}
