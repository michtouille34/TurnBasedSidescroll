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
		Damage = FMath::Max(1, Damage * (100 - GetGuardPercent()) / 100);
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

float UCombatantComponent::GetRageMultiplier() const
{
	if (HeroClass != EHeroClass::Berserker || Stats.MaxHP <= 0)
	{
		return 1.f;
	}
	const float MissingHP = 1.f - static_cast<float>(HP) / Stats.MaxHP;
	return 1.f + 0.75f * FMath::Clamp(MissingHP, 0.f, 1.f);
}

float UCombatantComponent::GetStrikeMultiplier(bool bPerfect) const
{
	const bool bDuelist = HeroClass == EHeroClass::Duelist;
	if (!bPerfect)
	{
		return bDuelist ? 0.8f : 1.f;
	}
	return 1.25f
		+ (HasSkill(EHeroSkill::CriticalStrike) ? 0.35f : 0.f)
		+ (bDuelist ? 0.25f : 0.f);
}

int32 UCombatantComponent::GetGuardPercent() const
{
	if (HasSkill(EHeroSkill::IronGuard))
	{
		return 75;
	}
	return HeroClass == EHeroClass::Berserker ? 30 : 50;
}

void UCombatantComponent::BeginCombat()
{
	bDefending = false;
	bSecondWindUsed = false;
	Poison = 0;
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
