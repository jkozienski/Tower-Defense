#pragma once
#include "game/Balance.h"
#include <array>
#include "game/PowerUps.h"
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
    meta::Levels permanent;
    int operator[](Kind kind) const {
        using P = meta::Power;
        int extra = 0;
        switch (kind) {
        case Damage: extra = permanent.bonus(P::Damage); break;
        case Speed: extra = permanent.bonus(P::Speed); break;
        case Range: extra = permanent.bonus(P::Range); break;
        case Critical: extra = permanent.bonus(P::Critical); break;
        case Bounty: extra = permanent.bonus(P::Kill); break;
        case Discount: extra = permanent.bonus(P::Discount); break;
        case Income: extra = permanent.bonus(P::Wave); break;
        case ElementalDamage:
            if (infusion()!=Count && infusion()!=IceInfusion) extra = permanent.bonus(P::Element);
            break;
        case ReactionDamage: if (infusion()!=Count) extra = permanent.bonus(P::Reaction); break;
        case EffectDuration: if (infusion()!=Count) extra = permanent.bonus(P::Duration); break;
        default:
            if (kind>=FireInfusion && kind<=LightningInfusion && totals[kind])
                extra = permanent.bonus(P::Infusion);
        }
        return std::min(definitions[kind].cap,totals[kind]+extra);
    }
    Kind infusion() const {
        for (auto k : {FireInfusion,IceInfusion,PoisonInfusion,LightningInfusion})
            if (totals[k]) return k;
        return Count;
    }
    Element element() const {
        switch (infusion()) {
        case FireInfusion: return Element::Fire;
        case IceInfusion: return Element::Ice;
        case PoisonInfusion: return Element::Poison;
        case LightningInfusion: return Element::Lightning;
        default: return Element::None;
        }
    }
    int chance() const { const auto k = infusion(); return k == Count ? 0 : (*this)[k]; }
    bool available(Kind kind) const {
        if (kind >= Count || (*this)[kind] >= definitions[kind].cap) return false;
        if (kind < FireInfusion || kind >= Heal) return true;
        const auto current = infusion();
        if (kind <= LightningInfusion) return current == Count || current == kind;
        return current != Count && !(kind == ElementalDamage && current == IceInfusion);
    }
    void add(Card card) {
        auto& value = totals[card.kind];
        value = std::min(value + card.amount(), definitions[card.kind].cap);
    }
    float factor(Kind kind) const { return 1.f + static_cast<float>((*this)[kind])/100.f; }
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
