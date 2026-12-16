#include <random>
#include <stdexcept>
#include "game/Map.h"

namespace {
Route loadRoute(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) throw std::runtime_error("Cannot open map: " + filename);
    return MapGenerator::read(input);
}

bool road(char tile) {
    return tile == 'T' || tile == 'X' || tile == 'E';
}

// Atlas masks use the low four bits in clockwise order, starting at north.
int roadMask(const Map& map, float x, float y) {
    return (road(map.getTile(x,y-1)) ? 1 : 0) |
           (road(map.getTile(x+1,y)) ? 2 : 0) |
           (road(map.getTile(x,y+1)) ? 4 : 0) |
           (road(map.getTile(x-1,y)) ? 8 : 0);
}

void appendTile(sf::VertexArray& mesh, sf::FloatRect cell, sf::FloatRect visible, sf::IntRect rect) {
    // At 128 -> 48, some pixel centers land exactly between texels. Inset the
    // source slightly so clipping a quad cannot change nearest-neighbor ties.
    constexpr float inset = 0.125f;
    const auto vertex = [&](float x, float y) {
        const float u = float(rect.left) + inset + (x-cell.left)/cell.width * (float(rect.width)-2*inset);
        const float v = float(rect.top) + inset + (y-cell.top)/cell.height * (float(rect.height)-2*inset);
        mesh.append(sf::Vertex({x,y},{u,v}));
    };
    const float right = visible.left + visible.width, bottom = visible.top + visible.height;
    vertex(visible.left, visible.top);
    vertex(right, visible.top);
    vertex(right, bottom);
    vertex(visible.left, bottom);
}
}

Map::Map(const std::string& filename, float tw, float th, TextureManager* textures,
         std::optional<sf::FloatRect> field)
    : Map(loadRoute(filename),tw,th,textures,field) {}

Map::Map(Route route, float tw, float th, TextureManager* textures, std::optional<sf::FloatRect> field)
    : grid(std::move(route.grid)), terrainAtlas(textures->getWorldAtlas().terrain), widthTile(tw), heightTile(th) {
    if (tw <= 0 || th <= 0 || grid.empty() || route.cells.size() < 2) throw std::runtime_error("Invalid map");
    const auto size = getSize();
    pathDistance = static_cast<int>(route.cells.size()) - 1;
    std::uint32_t pattern = 0;
    for (auto cell : route.cells) {
        const auto center = getTilePosition(static_cast<float>(cell.x),static_cast<float>(cell.y));
        distances.push_back(points.empty() ? 0.0 : distances.back() + (points.back().x == center.x ? th : tw));
        points.push_back(center);
        pattern = pattern * 31u + static_cast<unsigned>(cell.y * size.x + cell.x);
    }

    // Identical routes always have identical scenery. Never consume gameplay RNG.
    std::minstd_rand variation(pattern);
    for (int y = 0; y < size.y; ++y) {
        for (int x = 0; x < size.x; ++x) {
            const auto roll = variation();
            const sf::FloatRect cell(float(x)*tw, float(y)*th, tw, th);
            auto visible = cell;
            const bool inside = !field || cell.intersects(*field,visible);
            std::string name;
            if (road(grid[y][x])) {
                name = (roll % 2 ? "roadA" : "roadB") + std::to_string(roadMask(*this,float(x),float(y)));
            } else {
                // Keep flower and pebble patches sparse on buildable ground.
                const auto variant = roll % 32;
                name = "grass" + std::to_string(variant < 4 ? variant + 4 : variant % 4);
            }
            const auto rect = terrainAtlas.at(name).rect;
            if (inside) appendTile(terrain,cell,visible,rect);
            // Complete boundary tiles behind the clipped preview geometry during play.
            if (field && (!inside || cell!=visible)) appendTile(edges,cell,cell,rect);
        }
    }
}

sf::Vector2i Map::getSize() const {
    return sf::Vector2i(static_cast<int>(grid.front().size()), static_cast<int>(grid.size()));
}

char Map::getTile(float x, float y) const {
    if (!(y >= 0 && y < static_cast<float>(grid.size()))) return 'S';
    const auto& row = grid[static_cast<std::size_t>(y)];
    if (!(x >= 0 && x < static_cast<float>(row.size()))) return 'S';
    return row[static_cast<std::size_t>(x)];
}

const float& Map::getWidthTile() const
{
    return this->widthTile;
}

const float& Map::getHeightTile() const
{
    return this->heightTile;
}

float Map::getHeightMap() const
{
    return this->heightTile * static_cast<float>(getSize().y);
}
float Map::getWidthMap() const
{
    return this->widthTile * static_cast<float>(getSize().x);
}

sf::Vector2f Map::getEndTilePosition() const { return points.back(); }
sf::Vector2f Map::getPathTile() const { return points.front(); }

const int& Map::getPathDistance() const {
    return this->pathDistance;
}

bool Map::canPlaceTower(float x, float y) const {
    if (x < 0 || y < 0 || x >= this->getWidthMap() || y >= this->getHeightMap()) {
            return false;
    }

    char tile = this->getTile(x, y);

    return tile == '.';
}

const std::vector<std::vector<char>>& Map::getGrid() const {
    return grid;
}

sf::Vector2f Map::getTilePosition(float x, float y) const
{
    return sf::Vector2f(x * this->widthTile + this->widthTile / 2.0f, y * this->heightTile + this->heightTile / 2.0f);
}

void Map::render(sf::RenderTarget* target, bool extend) const {
    if (extend) target->draw(edges,&terrainAtlas.texture());
    target->draw(terrain, &terrainAtlas.texture());
}
