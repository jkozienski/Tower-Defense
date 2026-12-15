#pragma once
#include "game/Balance.h"
#include "game/PowerUps.h"
#include <filesystem>

namespace meta {
using Points = std::uint64_t;

// All mutations happen on the simulation thread. Game owns this across screens.
struct Profile {
    explicit Profile(std::filesystem::path file = {});
    bool save();
    bool writable() const { return !locked; }
    bool failed() const { return saveFailed || locked; }
private:
    std::filesystem::path path;
    friend class Run;
    unsigned activeRuns = 0;
    bool locked = false;
    bool saveFailed = false;
public:
    Points balance = 0;
    Points earned = 0;
    Points spent = 0;
    std::uint64_t games = 0;
    std::array<int, balance::crystals::multipliers.size()> best{};

    Levels levels;
    bool canBuy(std::size_t i) const {
        return activeRuns==0 && writable() && i<powers.size() && levels.values[i]<powers[i].limit &&
               balance>=cost(levels.values[i]);
    }
    bool buy(std::size_t i) {
        if (!canBuy(i)) return false;
        auto& level = levels.values[i];
        balance -= cost(level);
        spent += cost(level);
        ++level;
        if (save()) return true;
        --level;
        balance += cost(level);
        spent -= cost(level);
        return false;
    }
    bool reset() {
        if (activeRuns || !writable()) return false;
        const auto old = levels;
        balance += levels.invested();
        levels = {};
        if (save()) return true;
        levels = old;
        balance -= levels.invested();
        return false;
    }

    int highestWave() const { return *std::max_element(best.begin(),best.end()); }
};

constexpr Points totalFor(int completed, Difficulty difficulty) {
    if (completed <= 0) return 0;
    const Points thresholds = static_cast<Points>(completed / balance::crystals::interval);
    const Points base = thresholds * (thresholds + 1) / 2;
    return base * balance::crystals::multipliers.at(static_cast<std::size_t>(difficulty))
        / balance::crystals::denominator;
}

class Run {
    Profile& profile;
    const Difficulty difficulty;
    int completed = 0;
    Points earned = 0;

public:
    Run(Profile& account, Difficulty level) : profile(account), difficulty(level) {
        ++profile.games;
        profile.save();
        ++profile.activeRuns;
    }
    ~Run() { --profile.activeRuns; }
    Run(const Run&) = delete;
    Run& operator=(const Run&) = delete;

    int completedWaves() const { return completed; }
    Points crystals() const { return earned; }

    // Only the difference of cumulative totals preserves fractional rewards
    // between milestones. Replayed and out-of-order notifications are harmless.
    Points complete(int wave) {
        if (wave <= completed) return 0;
        const Points total = totalFor(wave,difficulty);
        const Points reward = total - earned;
        auto& record = profile.best.at(static_cast<std::size_t>(difficulty));
        const bool improved = wave > record;
        record = std::max(record,wave);
        completed = wave;
        earned = total;
        profile.balance += reward;
        profile.earned += reward;
        if (reward || improved || profile.failed()) profile.save();
        return reward;
    }
};
}
