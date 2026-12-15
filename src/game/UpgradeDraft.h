#pragma once
#include "entities/towers/Tower.h"

class UpgradeDraft {
    friend struct GameTests;
public:
    using Towers = std::vector<std::unique_ptr<Tower>>;
    UpgradeDraft(Player& owner, WaveManager& manager, const Towers& placed)
        : player(owner), waves(manager), towers(placed) {}
    void prepare();
    bool choose(std::size_t index);
    bool assign(Tower& tower);
    bool eligible(const Tower& tower) const;
    const auto& cards() const { return options; }
    const auto& selected() const { return target; }
    bool active() const { return !options.empty(); }
private:
    Player& player;
    WaveManager& waves;
    const Towers& towers;
    std::mt19937 rng{std::random_device{}()};
    std::vector<upgrades::Card> options;
    std::optional<upgrades::Card> target;
    void finish();
};
