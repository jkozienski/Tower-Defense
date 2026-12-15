#pragma once
#include <SFML/System/Vector2.hpp>

enum class DamageKind { Standard, Critical, Poison, Explosion, Structure };

// Called synchronously on the simulation/render thread after applying damage.
struct DamageSink {
    virtual ~DamageSink() = default;
    virtual void report(sf::Vector2f topCenter, int lostHundredths, DamageKind kind) = 0;
};
