#pragma once
#include "game/DamageSink.h"
#include <cstdint>

class Enemy;
class Player;

// One instance per source. Area hits and delayed ticks use the original
// source's record once per affected enemy on the simulation thread.
struct CombatStats {
    std::int64_t kills = 0, damageHundredths = 0, shots = 0, criticalHits = 0, coins = 0;
    std::int64_t elementalHundredths = 0, reactionHundredths = 0, reactions = 0;
    bool hit(Enemy& target, int hundredths, DamageKind kind, Player& owner, int bountyPercent);
};
