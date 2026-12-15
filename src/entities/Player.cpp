#include "entities/Player.h"

using namespace upgrades;

Player::Player(int hp, int points, int money, const meta::Levels& levels)
    : currentHP(std::clamp(hp+levels.bonus(meta::Power::Health),1,hpLimit)), maxHP(currentHP), startingHP(currentHP), score(points), coins(money+levels.bonus(meta::Power::Gold)) {
    bonuses.permanent = levels;
}

bool Player::canApply(Kind kind) const {
    if (kind == Heal) return currentHP < maxHP;
    if (kind == Capacity) return maxHP < hpLimit;
    return kind >= Heal && bonuses.available(kind);
}

bool Player::apply(Card card) {
    if (!canApply(card.kind)) return false;
    if (card.kind == Heal) increaseHealth(card.amount());
    else if (card.kind == Capacity) {
        const int change = std::min(hpLimit - maxHP, card.amount());
        maxHP += change;
        currentHP += change;
    } else bonuses.add(card);
    return true;
}

int Player::price(int base) const {
    return std::max(minimumPrice,(base * (100 - bonuses[Discount]) + 50)/100);
}

// Preserve fractional rewards even on low-value enemies.
int Player::reward(int base, int percent) {
    coinHundredths += base * (100 + percent);
    const int paid = coinHundredths / 100;
    increaseCoins(paid);
    coinHundredths %= 100;
    return paid;
}

void Player::increaseHealth(int amount) { currentHP += std::clamp(amount,0,maxHP-currentHP); }
void Player::decreaseHealth(int amount) { currentHP -= std::clamp(amount,0,currentHP); }
void Player::increaseScore(int amount) { score += amount; }
void Player::increaseCoins(int amount) { coins += amount; }
void Player::decreaseCoins(int amount) { coins = std::max(0,coins-amount); }
