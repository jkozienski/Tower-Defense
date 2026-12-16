#pragma once
#include <SFML/System/Vector2.hpp>

enum class Reaction { None, Shatter, ToxicExplosion, Superconduct, Overload, ThermalShock, ToxicChain, FrostVenom };
enum class DamageKind { Standard, Critical, Poison, Explosion, Structure, Burning, Lightning, Reaction };

// Called synchronously on the simulation/render thread after applying damage.
struct DamageSink {
    virtual ~DamageSink() = default;
    virtual void detonate(sf::Vector2f, float) {}
    virtual void reaction(sf::Vector2f, Reaction) {}
    virtual void report(sf::Vector2f topCenter, int lostHundredths, DamageKind kind) = 0;
};
