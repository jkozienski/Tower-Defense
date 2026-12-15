#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

namespace upgrades {
enum Kind { Damage, Speed, Range, Critical, Bounty, Heal, Discount, Income, Capacity, Count };
struct Definition {
    const char* name;
    const char* icon;
    std::array<int,3> amounts;
    int cap;
};
inline constexpr int initialHP = 5, hpLimit = 20, minimumPrice = 10;
inline constexpr int waveReward = 20, criticalMultiplier = 2;
inline constexpr double extraCarrierChance = 0.05;
inline constexpr std::array weights{70,25,5};
inline constexpr std::array prices{50,125,225};
inline constexpr std::array<Definition, Count> definitions{{
    {"Damage",       "Projectile1", {3,5,12}, 300},
    {"Attack speed", "TurretLVL2",  {3,6,10}, 300},
    {"Range",        "TurretLVL1",  {5,10,15},150},
    {"Crit chance",  "TurretLVL3",  {2,5,10}, 100},
    {"Kill coins",   "Coin",        {5,10,20},300},
    {"Restore HP",   "HPfull",      {1,2,3},  hpLimit},
    {"Build cost",   "Coin",        {3,5,10}, 80},
    {"Wave income",  "Coin",        {5,10,20},300},
    {"Max HP",       "HPfull",      {1,2,3},  hpLimit}
}};
static_assert(initialHP > 0 && hpLimit >= initialHP && definitions[Critical].cap <= 100);
struct Card {
    Kind kind;
    int rarity;
    bool local() const { return kind < Heal; }
    int amount() const { return definitions[kind].amounts[rarity]; }
};
class Modifiers {
    std::array<int,Count> totals{};
public:
    int operator[](Kind kind) const { return totals[kind]; }
    bool available(Kind kind) const { return totals[kind] < definitions[kind].cap; }
    void add(Card card) {
        auto& value = totals[card.kind];
        value = std::min(value + card.amount(), definitions[card.kind].cap);
    }
    float factor(Kind kind) const { return 1.f + static_cast<float>(totals[kind])/100.f; }
};

// Sample effects without replacement. Rarity is a separate draw per card.
template<class Eligible>
std::vector<Card> draw(std::mt19937& rng, Eligible eligible) {
    std::vector<Kind> pool;
    for (int i = 0; i < Count; ++i) {
        auto kind = static_cast<Kind>(i);
        if (eligible(kind)) pool.push_back(kind);
    }
    std::shuffle(pool.begin(),pool.end(),rng);
    std::discrete_distribution<int> rarity(weights.begin(),weights.end());
    std::vector<Card> result;
    for (auto kind : pool) {
        result.push_back({kind,rarity(rng)});
        if (result.size() == 3) break;
    }
    return result;
}
}
