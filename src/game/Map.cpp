#include <stdexcept>
#include "game/Map.h"

Map::Map(const std::string& filename, float tileWidth, float tileHeight, TextureManager* texturesIn)
    : pathTexture(texturesIn->getTexture("PathTile")), widthTile(tileWidth), heightTile(tileHeight) {
    std::ifstream input(filename);
    if (!input) throw std::runtime_error("Cannot open map: " + filename);

    const sf::Vector2f size(pathTexture.getSize());
    std::string line;
    while (std::getline(input, line)) {
        const float y = static_cast<float>(grid.size()) * heightTile;
        grid.emplace_back(line.begin(), line.end());
        for (std::size_t column = 0; column < line.size(); ++column) {
            if (line[column] != 'T') continue;
            ++pathDistance;
            const float x = static_cast<float>(column) * widthTile;
            if (x >= 1248.f) continue; // Preserve the original visible path boundary.
            path.append(sf::Vertex({x, y}, {0.f, 0.f}));
            path.append(sf::Vertex({x + size.x, y}, {size.x, 0.f}));
            path.append(sf::Vertex({x + size.x, y + size.y}, {size.x, size.y}));
            path.append(sf::Vertex({x, y + size.y}, {0.f, size.y}));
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
    return this->heightTile*15;
}
float Map::getWidthMap() const
{
    return this->widthTile*28;
}

sf::Vector2f Map::getEndTilePosition() const
{
   for (std::size_t y = 0; y < grid.size(); ++y) {
        for (std::size_t x = 0; x < grid[y].size(); ++x) {
            if (grid[y][x] == 'E') {
                return sf::Vector2f(static_cast<float>(x) * this->widthTile, static_cast<float>(y) * this->heightTile);
            }
        }
    }
    return sf::Vector2f(-1, -1);

}

sf::Vector2f Map::getPathTile() const
{
    for (std::size_t y = 0; y < grid.size(); ++y) {
        for (std::size_t x = 0; x < grid[y].size(); ++x) {
            if (grid[y][x] == 'T') {
                return sf::Vector2f(static_cast<float>(x) * this->widthTile, static_cast<float>(y) * this->heightTile);
            }
        }
    }
    return sf::Vector2f(-1, -1);

}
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
