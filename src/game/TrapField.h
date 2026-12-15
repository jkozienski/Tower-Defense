#pragma once
#include "entities/enemies/Enemy.h"
#include "game/CombatStats.h"
#include <memory>
#include <optional>

struct Trap {
    TrapKind kind;
    int hp;
    int wavesLeft;
    float cooldown = 0;
    int triggers = 0;
    CombatStats combat{};
};

class TrapField {
    using Units = std::vector<std::unique_ptr<Enemy>>;
    const Map& map;
    // Indexed by waypoint. Fixed storage keeps poison sources stable through the wave.
    std::vector<std::optional<Trap>> slots;
    std::size_t active = 0;
    void remove(std::size_t i);
    void trigger(std::size_t i, Enemy& unit, const Units& units, Player& player);
public:
    explicit TrapField(const Map& level) : map(level), slots(level.waypoints().size()) {}
    const auto& at(std::size_t i) const { return slots.at(i); }
    sf::FloatRect cell(std::size_t i) const;
    std::size_t indexAt(sf::Vector2f pos) const;
    bool available(std::size_t i, TrapKind kind, const Units& units) const;
    bool place(std::size_t i, TrapKind kind, const Units& units);
    // Called once after a successful primary application. None denotes a mine.
    static Reaction react(Enemy& unit, Element incoming, const Units& units, CombatStats& source,
                          Player& owner, int impact, int bounty = 0, double power = 1, double duration = 1);
    void finishWave();
    void update(float dt, const Units& units, Player& player, DamageSink* feedback);
};
