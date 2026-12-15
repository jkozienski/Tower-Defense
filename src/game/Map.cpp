#include <stdexcept>
#include "game/Map.h"

namespace {
Route loadRoute(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) throw std::runtime_error("Cannot open map: " + filename);
    return MapGenerator::read(input);
}
}

Map::Map(const std::string& filename, float tw, float th, TextureManager* textures)
    : Map(loadRoute(filename),tw,th,textures) {}

Map::Map(Route route, float tw, float th, TextureManager* textures)
    : grid(std::move(route.grid)), pathTexture(textures->getTexture("PathTile")), widthTile(tw), heightTile(th) {
    if (tw <= 0 || th <= 0 || route.cells.size() < 2) throw std::runtime_error("Invalid map");
    pathDistance = static_cast<int>(route.cells.size()) - 1;
    const sf::Vector2f size(pathTexture.getSize());
    for (auto cell : route.cells) {
        const auto center = getTilePosition(static_cast<float>(cell.x),static_cast<float>(cell.y));
        distances.push_back(points.empty() ? 0.0 : distances.back() + (points.back().x == center.x ? th : tw));
        points.push_back(center);
        float x = center.x - tw/2, y = center.y - th/2;
        path.append(sf::Vertex({x,y},{0,0}));
        path.append(sf::Vertex({x+tw,y},{size.x,0}));
        path.append(sf::Vertex({x+tw,y+th},size));
        path.append(sf::Vertex({x,y+th},{0,size.y}));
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

void Map::render(sf::RenderTarget* target) const {
    target->draw(path, &pathTexture);
}
