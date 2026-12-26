#include "Enemy/OverworldEnemy.h"

#include "Combat/CombatantComponent.h"
#include "Combat/CombatFeedbackComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/TBVisuals.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/SideScrollerCharacter.h"
#include "UObject/ConstructorHelpers.h"

AOverworldEnemy::AOverworldEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(40.f, 50.f);
	// Le heros traverse les ennemis : le contact est gere par le trigger.
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	// Pas besoin d'AIController : la patrouille est geree dans Tick.
	AutoPossessAI = EAutoPossessAI::Disabled;
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bRunPhysicsWithNoController = true;
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 720.f, 0.f);
	MoveComp->MaxWalkSpeed = PatrolSpeed;
	MoveComp->bCanWalkOffLedges = false; // ne tombe pas des plateformes
	MoveComp->bConstrainToPlane = true;
	MoveComp->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	MoveComp->bSnapToPlaneAtStart = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TBVisuals::CubePath);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Capsule);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.0f));

	Eye = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Eye"));
	Eye->SetupAttachment(Capsule);
	Eye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Eye->SetRelativeScale3D(FVector(0.15f, 0.5f, 0.15f));
	Eye->SetRelativeLocation(FVector(38.f, 0.f, 20.f));

	if (CubeMesh.Succeeded())
	{
		Body->SetStaticMesh(CubeMesh.Object);
		Eye->SetStaticMesh(CubeMesh.Object);
	}

	ContactTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ContactTrigger"));
	ContactTrigger->SetupAttachment(Capsule);
	ContactTrigger->SetBoxExtent(FVector(55.f, 55.f, 62.f));
	ContactTrigger->SetCollisionProfileName(TEXT("Trigger"));
	ContactTrigger->SetGenerateOverlapEvents(true);

	Combatant = CreateDefaultSubobject<UCombatantComponent>(TEXT("Combatant"));
	Combatant->DisplayName = TEXT("Slime");
	Combatant->Stats.MaxHP = 20;
	Combatant->Stats.MaxEnergy = 0;
	Combatant->Stats.Attack = 5;
	Combatant->Stats.Defense = 1;
	Combatant->Stats.Speed = 4;
	Combatant->XPReward = 8;

	Feedback = CreateDefaultSubobject<UCombatFeedbackComponent>(TEXT("Feedback"));
}

void AOverworldEnemy::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Couleurs visibles dans l'editeur.
	TBVisuals::SetColor(Body, Color);
	TBVisuals::SetColor(Eye, FLinearColor::White);
}

void AOverworldEnemy::BeginPlay()
{
	Super::BeginPlay();

	HomeX = GetActorLocation().X;
	GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
	Feedback->Setup(Body, Color, Eye);
	TBVisuals::SetColor(Eye, FLinearColor::White);
}

void AOverworldEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFrozen)
	{
		return;
	}

	// Patrouille : aller-retour autour du point d'apparition.
	if (PatrolDistance > 0.f)
	{
		const float X = GetActorLocation().X;
		if (X > HomeX + PatrolDistance)
		{
			PatrolDir = -1.f;
		}
		else if (X < HomeX - PatrolDistance)
		{
			PatrolDir = 1.f;
		}

		// Demi-tour si on est bloque contre un mur.
		if (GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(GetVelocity().X) < 5.f)
		{
			StuckTime += DeltaSeconds;
			if (StuckTime > 0.3f)
			{
				PatrolDir = -PatrolDir;
				StuckTime = 0.f;
			}
		}
		else
		{
			StuckTime = 0.f;
		}

		AddMovementInput(FVector(PatrolDir, 0.f, 0.f));
	}

	TryStartCombat();
}

void AOverworldEnemy::TryStartCombat()
{
	if (GetWorld()->GetTimeSeconds() < CooldownUntil)
	{
		return;
	}

	TArray<AActor*> Overlapping;
	ContactTrigger->GetOverlappingActors(Overlapping, ASideScrollerCharacter::StaticClass());
	for (AActor* Actor : Overlapping)
	{
		ASideScrollerCharacter* Hero = Cast<ASideScrollerCharacter>(Actor);
		if (!Hero || Hero->IsInCombat() || Hero->IsInvulnerable())
		{
			continue;
		}

		// Le heros tombe sur l'ennemi par le dessus => attaque surprise du heros.
		const float HeroFeetZ = Hero->GetActorLocation().Z - Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const bool bHeroStomp = Hero->GetVelocity().Z < 0.f && HeroFeetZ > GetActorLocation().Z;

		UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>();
		if (Combat && Combat->StartCombat(Hero, this, bHeroStomp))
		{
			if (bHeroStomp)
			{
				Hero->BounceOffEnemy();
			}
			return;
		}
	}
}

void AOverworldEnemy::EnterCombat(AActor* Opponent)
{
	bFrozen = true;
	GetCharacterMovement()->StopMovementImmediately();
	if (Opponent)
	{
		const float Dir = FMath::Sign(Opponent->GetActorLocation().X - GetActorLocation().X);
		SetActorRotation(FRotator(0.f, Dir >= 0.f ? 0.f : 180.f, 0.f));
	}
}

void AOverworldEnemy::ExitCombat(float CooldownSeconds)
{
	bFrozen = false;
	CooldownUntil = GetWorld()->GetTimeSeconds() + CooldownSeconds;
}

void AOverworldEnemy::OnDefeated()
{
	Destroy();
}
