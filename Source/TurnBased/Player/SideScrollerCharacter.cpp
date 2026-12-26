#include "Player/SideScrollerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Combat/CombatantComponent.h"
#include "Combat/CombatFeedbackComponent.h"
#include "Combat/CombatSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Game/TBVisuals.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "UObject/ConstructorHelpers.h"

ASideScrollerCharacter::ASideScrollerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 90.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	JumpMaxCount = 2; // double saut

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 2000.f, 0.f);
	MoveComp->GravityScale = 2.5f;
	MoveComp->JumpZVelocity = 1100.f;
	MoveComp->AirControl = 0.85f;
	MoveComp->MaxWalkSpeed = 600.f;
	MoveComp->GroundFriction = 8.f;
	MoveComp->BrakingDecelerationWalking = 3000.f;
	MoveComp->FallingLateralFriction = 3.f;
	// Jeu en 2D : on reste sur le plan X/Z.
	MoveComp->bConstrainToPlane = true;
	MoveComp->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	MoveComp->bSnapToPlaneAtStart = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TBVisuals::CubePath);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetRelativeScale3D(FVector(0.6f, 0.5f, 1.8f));

	Visor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visor"));
	Visor->SetupAttachment(GetCapsuleComponent());
	Visor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visor->SetRelativeScale3D(FVector(0.2f, 0.4f, 0.15f));
	Visor->SetRelativeLocation(FVector(30.f, 0.f, 50.f));

	if (CubeMesh.Succeeded())
	{
		Body->SetStaticMesh(CubeMesh.Object);
		Visor->SetStaticMesh(CubeMesh.Object);
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(-5.f, -90.f, 0.f));
	CameraBoom->TargetArmLength = ExploreArmLength;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 120.f);
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	Combatant = CreateDefaultSubobject<UCombatantComponent>(TEXT("Combatant"));
	Combatant->DisplayName = TEXT("Héros");
	Combatant->Stats.MaxHP = 40;
	Combatant->Stats.MaxEnergy = 10;
	Combatant->Stats.Attack = 8;
	Combatant->Stats.Defense = 3;
	Combatant->Stats.Speed = 6;

	Feedback = CreateDefaultSubobject<UCombatFeedbackComponent>(TEXT("Feedback"));
}

void ASideScrollerCharacter::BeginPlay()
{
	Super::BeginPlay();

	Feedback->Setup(Body, FLinearColor(0.1f, 0.35f, 0.9f), Visor);
	TBVisuals::SetColor(Visor, FLinearColor(1.f, 0.9f, 0.3f));
	CheckpointLocation = GetActorLocation();
}

void ASideScrollerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Zoom camera en combat.
	const float TargetLength = bInCombat ? CombatArmLength : ExploreArmLength;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetLength, DeltaSeconds, 4.f);

	// Secousse de camera qui s'amortit apres un impact.
	CameraShakeStrength = FMath::FInterpTo(CameraShakeStrength, 0.f, DeltaSeconds, 9.f);
	Camera->SetRelativeLocation(FVector(0.f,
		FMath::FRandRange(-1.f, 1.f) * CameraShakeStrength,
		FMath::FRandRange(-1.f, 1.f) * CameraShakeStrength));

	// Clignotement pendant l'invulnerabilite.
	const bool bBlink = IsInvulnerable() && FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.2f) < 0.1f;
	Body->SetVisibility(!bBlink);

	if (!bInCombat && GetActorLocation().Z < CheckpointLocation.Z + FallRespawnZ)
	{
		RespawnAtCheckpoint();
	}
}

void ASideScrollerCharacter::ShakeCamera(float Strength)
{
	CameraShakeStrength = FMath::Max(CameraShakeStrength, Strength);
}

void ASideScrollerCharacter::EnsureDefaultInput()
{
	if (!MoveAction)
	{
		MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move"));
		MoveAction->ValueType = EInputActionValueType::Axis1D;
	}
	if (!JumpAction)
	{
		JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
		JumpAction->ValueType = EInputActionValueType::Boolean;
	}
	if (!MappingContext)
	{
		MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_SideScroller"));

		auto MapNegated = [this](const FKey& Key)
		{
			FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, Key);
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
		};

		MappingContext->MapKey(MoveAction, EKeys::D);
		MappingContext->MapKey(MoveAction, EKeys::Right);
		MappingContext->MapKey(MoveAction, EKeys::Gamepad_LeftX);
		MapNegated(EKeys::A);
		MapNegated(EKeys::Q); // clavier AZERTY
		MapNegated(EKeys::Left);

		MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
		MappingContext->MapKey(JumpAction, EKeys::Up);
		MappingContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	}
}

void ASideScrollerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	EnsureDefaultInput();
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void ASideScrollerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	EnsureDefaultInput();
	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASideScrollerCharacter::Move);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ASideScrollerCharacter::StartJump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ASideScrollerCharacter::StopJump);
	}
}

void ASideScrollerCharacter::Move(const FInputActionValue& Value)
{
	if (bInCombat)
	{
		return;
	}
	AddMovementInput(FVector(1.f, 0.f, 0.f), Value.Get<float>());
}

void ASideScrollerCharacter::StartJump()
{
	if (!bInCombat)
	{
		Jump();
	}
	else if (UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>())
	{
		// En combat, la touche de saut sert a viser l'impact (coup parfait / parade).
		Combat->SubmitTimedPress();
	}
}

void ASideScrollerCharacter::StopJump()
{
	StopJumping();
}

bool ASideScrollerCharacter::IsInvulnerable() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < InvulnerableUntil;
}

void ASideScrollerCharacter::EnterCombat(AActor* Opponent)
{
	bInCombat = true;
	StopJumping();

	// On garde la gravite (le heros retombe au sol) mais on coupe l'elan horizontal.
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->Velocity.X = 0.f;
	MoveComp->Velocity.Z = FMath::Min(MoveComp->Velocity.Z, 0.f);

	if (Opponent)
	{
		const float Dir = FMath::Sign(Opponent->GetActorLocation().X - GetActorLocation().X);
		SetActorRotation(FRotator(0.f, Dir >= 0.f ? 0.f : 180.f, 0.f));
	}
}

void ASideScrollerCharacter::ExitCombat(AActor* KnockbackFrom)
{
	bInCombat = false;
	InvulnerableUntil = GetWorld()->GetTimeSeconds() + InvulnerabilityAfterCombat;

	if (KnockbackFrom)
	{
		float Dir = FMath::Sign(GetActorLocation().X - KnockbackFrom->GetActorLocation().X);
		if (Dir == 0.f)
		{
			Dir = -1.f;
		}
		LaunchCharacter(FVector(Dir * 700.f, 0.f, 500.f), true, true);
	}
}

void ASideScrollerCharacter::BounceOffEnemy()
{
	LaunchCharacter(FVector(0.f, 0.f, 600.f), false, true);
}

void ASideScrollerCharacter::SetCheckpoint(const FVector& Location)
{
	CheckpointLocation = Location;
}

void ASideScrollerCharacter::RespawnAtCheckpoint()
{
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocation(CheckpointLocation, false, nullptr, ETeleportType::ResetPhysics);
	Combatant->RestoreFull();
	InvulnerableUntil = GetWorld()->GetTimeSeconds() + InvulnerabilityAfterCombat;
}
