#include "Combat/CombatFeedbackComponent.h"

#include "Combat/CombatSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Game/TBVisuals.h"
#include "GameFramework/Actor.h"

namespace
{
	constexpr float WindupDistance = 30.f;  // recul pendant l'elan
	constexpr float LungeDistance = 70.f;   // avancee a l'impact
	constexpr float ShakeDistance = 14.f;
	constexpr float FlashDuration = 0.15f;
	const FLinearColor HitColor(1.f, 0.05f, 0.05f);
}

UCombatFeedbackComponent::UCombatFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatFeedbackComponent::Setup(UStaticMeshComponent* InBody, const FLinearColor& InBodyColor, UStaticMeshComponent* InAccessory)
{
	Body = InBody;
	Accessory = InAccessory;
	BodyColor = InBodyColor;
	BodyBaseLocation = Body ? Body->GetRelativeLocation() : FVector::ZeroVector;
	AccessoryBaseLocation = Accessory ? Accessory->GetRelativeLocation() : FVector::ZeroVector;
	TBVisuals::SetColor(Body, BodyColor);
}

void UCombatFeedbackComponent::PlayHit(float Strength)
{
	ShakeStrength = Strength;
	FlashTimeLeft = FlashDuration;
	TBVisuals::SetColor(Body, HitColor);
}

void UCombatFeedbackComponent::UpdateLunge(float DeltaTime)
{
	const UCombatSubsystem* Combat = GetWorld()->GetSubsystem<UCombatSubsystem>();
	if (!Combat || Combat->GetStrikeAttacker() != GetOwner())
	{
		LungeOffset = FMath::FInterpTo(LungeOffset, 0.f, DeltaTime, 10.f);
		return;
	}

	// La charge demarre quand la fenetre de timing s'ouvre : le bon moment se lit sur le personnage.
	const float Progress = Combat->GetStrikeProgress();
	const float WindowStart = Combat->GetTimingWindowStart();
	if (Progress < WindowStart)
	{
		LungeOffset = -WindupDistance * FMath::SmoothStep(0.f, WindowStart, Progress);
	}
	else
	{
		const float Alpha = (Progress - WindowStart) / FMath::Max(1.f - WindowStart, KINDA_SMALL_NUMBER);
		LungeOffset = FMath::Lerp(-WindupDistance, LungeDistance, Alpha * Alpha);
	}
}

void UCombatFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (FlashTimeLeft > 0.f)
	{
		FlashTimeLeft -= DeltaTime;
		if (FlashTimeLeft <= 0.f)
		{
			TBVisuals::SetColor(Body, BodyColor);
		}
	}

	UpdateLunge(DeltaTime);

	ShakeStrength = FMath::FInterpTo(ShakeStrength, 0.f, DeltaTime, 8.f);
	const float Shake = FMath::FRandRange(-1.f, 1.f) * ShakeStrength * ShakeDistance;

	// Les acteurs sont orientes vers leur adversaire : +X local = vers l'avant.
	const FVector Offset(LungeOffset + Shake, 0.f, 0.f);
	if (Body)
	{
		Body->SetRelativeLocation(BodyBaseLocation + Offset);
	}
	if (Accessory)
	{
		Accessory->SetRelativeLocation(AccessoryBaseLocation + Offset);
	}
}
