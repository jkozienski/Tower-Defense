#pragma once
#include "game/Upgrades.h"

class Player {
    int currentHP, maxHP, startingHP;
    int score, coins;
    int coinHundredths = 0;
    upgrades::Modifiers bonuses;
public:
    Player(int initialHealth, int initialScore, int initialCoins, const meta::Levels& levels = {});
    int getStartingHP() const { return startingHP; }
    int getHealth() const { return currentHP; }
    int getMaxHP() const { return maxHP; }
    int getScore() const { return score; }
    int getCoins() const { return coins; }
    const auto& globals() const { return bonuses; }
    bool canApply(upgrades::Kind kind) const;
    bool apply(upgrades::Card card);
    int price(int base) const;
    int reward(int base, int percent);
    void increaseHealth(int amount);
    void decreaseHealth(int amount);
    void increaseScore(int amount);
    void increaseCoins(int amount);
    void decreaseCoins(int amount);
};
