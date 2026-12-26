#include "Combat/CombatantComponent.h"

UCombatantComponent::UCombatantComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCombatantComponent::BeginPlay()
{
	Super::BeginPlay();
	RestoreFull();
}

int32 UCombatantComponent::ReceiveDamage(int32 RawDamage, float Multiplier)
{
	int32 Damage = FMath::Max(1, RawDamage - Stats.Defense);
	if (bDefending)
	{
		Damage = FMath::Max(1, Damage / (HasSkill(EHeroSkill::IronGuard) ? 4 : 2));
	}
	Damage = FMath::Max(1, FMath::RoundToInt(Damage * Multiplier));
	if (Damage >= HP && IsSecondWindReady())
	{
		bSecondWindUsed = true;
		HP = 1;
		return Damage;
	}
	HP = FMath::Max(0, HP - Damage);
	return Damage;
}

void UCombatantComponent::BeginCombat()
{
	bDefending = false;
	bSecondWindUsed = false;
}

int32 UCombatantComponent::Heal(int32 Amount)
{
	const int32 OldHP = HP;
	HP = FMath::Clamp(HP + Amount, 0, Stats.MaxHP);
	return HP - OldHP;
}

void UCombatantComponent::RestoreFull()
{
	HP = Stats.MaxHP;
	Energy = Stats.MaxEnergy;
	bDefending = false;
	bReviveUsed = false;
}

bool UCombatantComponent::TryRevive()
{
	if (Trait != ECombatTrait::Undying || bReviveUsed || !IsDead())
	{
		return false;
	}
	bReviveUsed = true;
	HP = FMath::Max(1, FMath::RoundToInt(Stats.MaxHP * 0.4f));
	return true;
}

bool UCombatantComponent::SpendEnergy(int32 Amount)
{
	if (Energy < Amount)
	{
		return false;
	}
	Energy -= Amount;
	return true;
}

void UCombatantComponent::AddEnergy(int32 Amount)
{
	Energy = FMath::Clamp(Energy + Amount, 0, Stats.MaxEnergy);
}

int32 UCombatantComponent::GainXP(int32 Amount)
{
	XP += Amount;
	int32 LevelsGained = 0;
	while (XP >= XPToNextLevel())
	{
		XP -= XPToNextLevel();
		++Level;
		++LevelsGained;
		Stats.MaxHP += 5;
		Stats.MaxEnergy += 2;
		Stats.Attack += 2;
		Stats.Defense += 1;
		Stats.Speed += 1;
	}
	if (LevelsGained > 0)
	{
		RestoreFull();
	}
	return LevelsGained;
}
