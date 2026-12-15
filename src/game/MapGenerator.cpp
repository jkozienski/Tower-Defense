#include "game/MapGenerator.h"
#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>

MapGenerationConfig MapGenerationConfig::preset(Difficulty level, std::uint32_t seed) {
    MapGenerationConfig c;
    c.seed = seed;
    if (level == Difficulty::Easy) {
        c.minLength = 49; c.maxLength = 60;
        c.minSites = 60; c.maxSites = 100;
        c.minTurns = 10; c.maxTurns = 14;
    } else if (level == Difficulty::Hard) {
        c.minLength = 33; c.maxLength = 40;
        c.minSites = 36; c.maxSites = 65;
        c.minTurns = 4; c.maxTurns = 8;
    }
    return c;
}

namespace {
using Cell = sf::Vector2i;
const Cell directions[]{{1,0}, {-1,0}, {0,1}, {0,-1}};
bool road(char c) { return c == 'T' || c == 'X' || c == 'E'; }

char tile(const Grid& g, Cell p) {
    if (p.y < 0 || p.x < 0 || p.y >= static_cast<int>(g.size()) ||
        p.x >= static_cast<int>(g.front().size())) return 'S';
    return g[p.y][p.x];
}
}

Route MapGenerator::read(std::istream& input) {
    Grid g;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        g.emplace_back(line.begin(), line.end());
    }
    if (input.bad()) throw std::runtime_error("Map read failed");
    while (!g.empty() && g.back().empty()) g.pop_back();
    return validate(std::move(g));
}

Route MapGenerator::validate(Grid g) {
    if (g.empty()) throw std::runtime_error("Empty map");
    for (std::size_t y = 0; y < g.size(); ++y)
        if (g[y].empty() || g[y].size() != g.front().size())
            throw std::runtime_error("Invalid map width at row " + std::to_string(y + 1));

    Route result;
    Cell start;
    int starts = 0, ends = 0, count = 0;
    for (int y = 0; y < static_cast<int>(g.size()); ++y) {
        for (int x = 0; x < static_cast<int>(g.front().size()); ++x) {
            Cell p{x,y};
            char c = tile(g,p);
            if (c == 'S') continue;
            if (c == '.') {
                for (auto d : directions)
                    if (tile(g,p+d) == 'T') { ++result.sites; break; }
                continue;
            }
            if (!road(c)) throw std::runtime_error("Invalid tile at row " + std::to_string(y+1));
            if (c == 'X') { start = p; ++starts; }
            if (c == 'E') ++ends;
            ++count;
            int degree = 0;
            for (auto d : directions) degree += road(tile(g,p+d));
            if (degree != (c == 'T' ? 2 : 1)) throw std::runtime_error("Branch or broken road");
        }
    }
    if (starts != 1 || ends != 1 || !result.sites) throw std::runtime_error("Invalid endpoints or no sites");

    // Degree checks give a unique successor. Count also catches disconnected cycles.
    Cell prev{-1,-1}, current = start;
    for (;;) {
        result.cells.push_back(current);
        if (tile(g,current) == 'E') break;
        for (auto d : directions) {
            Cell next = current+d;
            if (next != prev && road(tile(g,next))) {
                prev = current;
                current = next;
                break;
            }
        }
    }
    if (static_cast<int>(result.cells.size()) != count) throw std::runtime_error("Disconnected road");
    result.grid = std::move(g);
    return result;
}

std::optional<Route> MapGenerator::generate(const MapGenerationConfig& c) {
    // Keep five HUD rows, the top border and two exit columns outside the build area.
    const int w = c.width, h = c.height;
    if (w < 8 || h < 10 || w > 256 || h > 256 || c.minSegment < 1 ||
        c.minSegment > w || c.gap < 1 || c.gap >= w || c.minTurns < 2 ||
        c.maxTurns > 2*w || c.minTurns > c.maxTurns || c.stepLimit < w-1) return {};
    const int spacing = std::max(c.minSegment, c.gap+1);
    const int low = (c.minTurns+1)/2;
    const int high = std::min(c.maxTurns/2, (w-3)/spacing-1);
    if (low > high) return {};
    std::mt19937 rng(c.seed);
    auto pick = [&](int a, int b) { return std::uniform_int_distribution<int>(a,b)(rng); };
    for (int attempt = 0; attempt < c.attempts; ++attempt) {
        const int bends = pick(low,high);
        // Distribute spare columns across straight runs, keeping space between turns.
        std::vector<int> runs(bends+1, spacing);
        for (int i = spacing*(bends+1); i < w-1; ++i) ++runs[pick(0,bends)];
        const int reverse = bends >= 3 && pick(0,3) == 0 ? pick(1,bends-1) : -1;
        Grid g(h, std::vector<char>(w,'S'));
        for (int y = 1; y <= h-6; ++y) std::fill(g[y].begin()+1,g[y].end()-2,'.');
        // The score label occupies the top-right portion of the first build row.
        std::fill(g[1].begin()+w*4/7,g[1].end(),'S');
        Cell p{0,pick(2,h-6)};
        g[p.y][0] = 'X';
        int steps = 0;
        // A new cell may approach only its immediate predecessors along the road.
        std::vector<Cell> history{p};
        auto extend = [&](Cell dir, int n) {
            for (int i = 0; i < n; ++i) {
                if (++steps > c.stepLimit || steps > c.maxLength) return false;
                p += dir;
                if (p.x < 1 || p.x >= w || p.y < 2 || p.y > h-6 || road(tile(g,p))) return false;
                for (int j = 0; j < steps-c.gap; ++j) {
                    const auto delta = p-history[j];
                    if (std::abs(delta.x)+std::abs(delta.y) <= c.gap) return false;
                }
                history.push_back(p);
                g[p.y][p.x] = 'T';
            }
            return true;
        };
        bool valid = true;
        for (int i = 0; i < bends; ++i) {
            const int dx = i == reverse ? -spacing : runs[i];
            if (p.x+dx > w-4 || !extend({dx > 0 ? 1 : -1,0},std::abs(dx))) { valid=false; break; }
            std::vector<int> rows;
            for (int y = 2; y <= h-6; ++y)
                if (std::abs(y-p.y) >= spacing) rows.push_back(y);
            if (rows.empty()) { valid=false; break; }
            const int dy = rows[pick(0,static_cast<int>(rows.size())-1)]-p.y;
            if (!extend({0,dy > 0 ? 1 : -1},std::abs(dy))) { valid=false; break; }
        }
        if (!valid || !extend({1,0},w-1-p.x) || steps < c.minLength) continue;
        g[p.y][p.x] = 'E';
        auto route = validate(std::move(g));
        if (route.sites >= c.minSites && route.sites <= c.maxSites) return route;
    }
    return {};
}
