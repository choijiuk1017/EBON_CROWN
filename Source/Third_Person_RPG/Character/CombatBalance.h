#pragma once

#include "CoreMinimal.h"

// Runtime tuning is applied after Blueprint BeginPlay. Original assets remain editable.
namespace CombatBalance
{
    constexpr int32 UnarmedAttackPower(int32 Strength)
    {
        return 50 + 2 * Strength + (Strength > 10 ? 6 * (Strength - 10) : 0);
    }

    bool Apply(const UObject* Actor, int32& MaxHP, int32& CurrentHP,
        int32& AttackPower, int32& Defense, int32& Reward, bool* AttackStaggerResistance = nullptr);
    int32 PatternDamage(const UObject* Actor, float AuthoredDamage);
    int32 LevelUpCost(int32 TargetLevel);
}
