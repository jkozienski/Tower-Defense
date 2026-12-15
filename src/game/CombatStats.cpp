#include "game/CombatStats.h"
#include "entities/enemies/Enemy.h"

bool CombatStats::hit(Enemy& target, int hundredths, DamageKind kind, Player& owner, int bountyPercent) {
    if (hundredths <= 0 || !target.getAlive() || target.getFinished() || target.getHealth() <= 0)
        return false;
    const int lost = target.takeHit(hundredths,kind);
    damageHundredths += lost;
    if (kind == DamageKind::Critical) ++criticalHits;
    if (target.getHealth() > 0) return false;

    target.setAlive(false);
    ++kills;
    owner.increaseScore(target.getScore());
    coins += owner.reward(target.getCoins(),bountyPercent);
    return true;
}
