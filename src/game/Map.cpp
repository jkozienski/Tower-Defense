#include "game/Map.h"

Map::Map(const std::string& filename, float widthTile, float heightTile, TextureManager* textureManager) : widthTile(widthTile), heightTile(heightTile), textureManager(textureManager){
    this->sprite.setTexture(this->textureManager->getTexture("PathTile"));
    std::ifstream mapFile(filename);
    if (mapFile.is_open()) {
        std::string line;

        while (std::getline(mapFile, line)) {
            std::vector<char> row;
            std::vector<sf::RectangleShape> rowRects;

            for (char symbol : line) {
                row.push_back(symbol);

                sf::RectangleShape rect(sf::Vector2f(widthTile, heightTile));
                rect.setFillColor(sf::Color::Transparent);
                rect.setOutlineThickness(0.1f);
                rect.setOutlineColor(sf::Color::Black);

                rowRects.push_back(rect);
            }

            grid.push_back(row);
            rects.push_back(rowRects);

        }

        mapFile.close();
        this->pathDistance = 0;
    }
    else {
        std::cerr << "Nie mozna otworzyc pliku "<< filename << std::endl;
    }
}

sf::Vector2i Map::getSize() const {
    return sf::Vector2i(grid[0].size(), grid.size());
}

char Map::getTile(float x, float y) const {
    return grid[y][x]; // Tile coordinates, indexed by row first.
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

const bool& Map::getIsTileFree() const
{
    return this->isTileFree;
}

sf::Vector2f Map::getEndTilePosition() const
{
   for (int y = 0; y < grid.size(); ++y) {
        for (int x = 0; x < grid[y].size(); ++x) {
            if (grid[y][x] == 'E') {
                return sf::Vector2f(x * this->widthTile, y * this->heightTile);
            }
        }
    }
    return sf::Vector2f(-1, -1);

}

sf::Vector2f Map::getPathTile() const
{
    for (int y = 0; y < grid.size(); ++y) {
        for (int x = 0; x < grid[y].size(); ++x) {
            if (grid[y][x] == 'T') {
                return sf::Vector2f(x * this->widthTile, y * this->heightTile);
            }
        }
    }
    return sf::Vector2f(-1, -1);

}
void Map::setWidthTile(float width)
{
    this->widthTile = width;

}
void Map::setHeightTile(float height)
{
    this->heightTile = height;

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

void Map::update(const float& dt)
{
}

void Map::render(sf::RenderWindow* target) {

    for (size_t y = 0; y < grid.size(); ++y) {
        for (size_t x = 0; x < grid[y].size(); ++x) {

            if (grid[y][x] == 'T') {
                this->isTileFree = false;
                sf::Color tileColor = sf::Color::Magenta;
                tileColor.a = 64;
                rects[y][x].setFillColor(tileColor);

                if (x * this->widthTile < 1248) {
                    sprite.setPosition(x * this->widthTile, y * this->heightTile);
                    target->draw(sprite);
                }
                this->pathDistance++;

            }
            else if (grid[y][x] == 'E') {
                this->isTileFree = false;
                sf::Color tileColor = sf::Color::Red;
                tileColor.a = 64;
                rects[y][x].setFillColor(tileColor);
            }
            else if (grid[y][x] == 'S') {
                this->isTileFree = false;
                sf::Color tileColor = sf::Color::Blue;
                tileColor.a = 64;
                rects[y][x].setFillColor(tileColor);
            }
            else if (grid[y][x] == 'X') {
                this->isTileFree = false;
                sf::Color tileColor = sf::Color::Green;
                tileColor.a = 64;
                rects[y][x].setFillColor(tileColor);
            }
            else {
                this->isTileFree = true;
                sf::Color tileColor = sf::Color::White;
                tileColor.a = 32;
                target->draw(rects[y][x]);

            }

        }
    }

}
