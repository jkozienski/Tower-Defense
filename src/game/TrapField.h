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
    float flash = 0; // Presentation only, independent of rearming.
};

class TrapField {
    using Units = std::vector<std::unique_ptr<Enemy>>;
    const Map& map;
    meta::Levels levels;
    // Indexed by waypoint. Fixed storage keeps poison sources stable through the wave.
    std::vector<std::optional<Trap>> slots;
    std::size_t active = 0;
    void remove(std::size_t i);
    void trigger(std::size_t i, Enemy& unit, const Units& units, Player& player);
public:
    explicit TrapField(const Map& level, const meta::Levels& upgrades = {}) : map(level), levels(upgrades), slots(level.waypoints().size()) {}
    int barrierHP() const {
        return (balance::trap(TrapKind::Barricade).hp*(100+levels.bonus(meta::Power::Barrier))+50)/100;
    }
    float strength() const { return 1.f + float(levels.bonus(meta::Power::Traps))/100.f; }
    float slow() const { return (1-balance::slowFactor)*strength(); }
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
