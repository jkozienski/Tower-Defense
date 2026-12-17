#pragma once
#include "game/Balance.h"
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <istream>
#include <optional>
#include <vector>

using Grid = std::vector<std::vector<char>>;

struct MapGenerationConfig {
    int width = 28, height = 15;
    int minLength = balance::profile(Difficulty::Medium).lengthMin, maxLength = balance::profile(Difficulty::Medium).lengthMax;
    int minSites = balance::profile(Difficulty::Medium).sitesMin, maxSites = balance::profile(Difficulty::Medium).sitesMax;
    int minTurns = balance::profile(Difficulty::Medium).turnsMin, maxTurns = balance::profile(Difficulty::Medium).turnsMax;
    int minSegment = 2, gap = 1;
    int attempts = 128, stepLimit = 128;
    std::uint32_t seed = 0;
    static MapGenerationConfig preset(Difficulty level, std::uint32_t seed);
};

struct Route {
    Grid grid;
    std::vector<sf::Vector2i> cells;
    int sites = 0;
};

namespace MapGenerator {
    // Historical HUD margins still define the site count used to rate a route.
    constexpr bool legacyMargin(int x,int y,int w,int h) {
        return x==0 || x>=w-2 || y==0 || y>=h-5 || (y==1 && x>=w*4/7);
    }
    Route validate(Grid grid);
    Route read(std::istream& input);
    std::optional<Route> generate(const MapGenerationConfig& config);
}
