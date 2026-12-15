#pragma once
#include <vector>
#include <fstream>
#include <string>
#include <iostream>

#include <SFML/Graphics.hpp>
#include "resources/TextureManager.h"

class Map {
protected:

    std::vector<std::vector<sf::RectangleShape>> rects;
    std::vector<std::vector<char>> grid;
    TextureManager* textureManager;
    sf::Sprite sprite;
    int pathDistance;
    float widthTile;
    float heightTile;
    bool isTileFree;

public:

    Map(const std::string& filename, float widthTile, float heightTile, TextureManager* textureManager);

    sf::Vector2i getSize() const;
    char getTile(float x, float y) const;

    const float& getWidthTile() const;
    const float& getHeightTile() const;
    float getHeightMap() const;
    float getWidthMap() const;
    const bool& getIsTileFree() const;
    const int& getPathDistance() const;

    sf::Vector2f getEndTilePosition() const;
    sf::Vector2f getPathTile() const;

    void setWidthTile(float width);
    void setHeightTile(float height);

    bool canPlaceTower(float x, float y) const;

    const std::vector<std::vector<char>>& getGrid() const;
    sf::Vector2f getTilePosition(float x, float y) const;

    void update(const float& dt);
    void render(sf::RenderWindow* target);
};
