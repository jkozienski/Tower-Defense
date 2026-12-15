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
    Route validate(Grid grid);
    Route read(std::istream& input);
    std::optional<Route> generate(const MapGenerationConfig& config);
}
