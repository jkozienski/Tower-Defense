#pragma once
#include "game/Balance.h"
#include <array>
#include <random>
#include <vector>

namespace upgrades {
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
