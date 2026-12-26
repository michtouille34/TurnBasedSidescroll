#include "Game/Checkpoint.h"

#include "Combat/CombatantComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Game/TBVisuals.h"
#include "Player/SideScrollerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ACheckpoint::ACheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(60.f, 100.f, 120.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TBVisuals::CubePath);
	Pillar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pillar"));
	Pillar->SetupAttachment(Trigger);
	Pillar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pillar->SetRelativeScale3D(FVector(0.3f, 0.3f, 2.2f));
	Pillar->SetRelativeLocation(FVector(0.f, 60.f, -10.f)); // legerement en arriere-plan
	if (CubeMesh.Succeeded())
	{
		Pillar->SetStaticMesh(CubeMesh.Object);
	}
}

void ACheckpoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	TBVisuals::SetColor(Pillar, FLinearColor(0.2f, 0.8f, 0.3f)); // visible dans l'editeur
}

void ACheckpoint::BeginPlay()
{
	Super::BeginPlay();
	TBVisuals::SetColor(Pillar, FLinearColor(0.2f, 0.8f, 0.3f));
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ACheckpoint::OnOverlap);
}

void ACheckpoint::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(OtherActor);
	if (!Hero || Hero->IsInCombat())
	{
		return;
	}

	Hero->SetCheckpoint(GetActorLocation());
	Hero->GetCombatant()->RestoreFull();

	if (!bActivated)
	{
		bActivated = true;
		TBVisuals::SetColor(Pillar, FLinearColor(1.f, 0.8f, 0.1f));
	}
}
