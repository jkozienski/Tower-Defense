#pragma once
#include "game/MapGenerator.h"
#include <vector>
#include <optional>
#include <fstream>
#include <string>
#include <iostream>

#include <SFML/Graphics.hpp>
#include "resources/TextureManager.h"

class Map {
protected:

    std::vector<std::vector<char>> grid;
    const SpriteAtlas& terrainAtlas;
    sf::VertexArray terrain{sf::Quads}, edges{sf::Quads};
    std::vector<sf::Vector2f> points;
    std::vector<double> distances;
    int pathDistance = 0;
    float widthTile;
    float heightTile;

public:

    Map(Route route, float tileWidth, float tileHeight, TextureManager* texturesIn,
        std::optional<sf::FloatRect> field = std::nullopt);
    const auto& waypoints() const { return points; }
    const auto& cumulativeDistances() const { return distances; }
    Map(const std::string& filename, float tileWidth, float tileHeight, TextureManager* texturesIn,
        std::optional<sf::FloatRect> field = std::nullopt);

    sf::Vector2i getSize() const;
    char getTile(float x, float y) const;

    const float& getWidthTile() const;
    const float& getHeightTile() const;
    float getHeightMap() const;
    float getWidthMap() const;
    const int& getPathDistance() const;

    sf::Vector2f getEndTilePosition() const;
    sf::Vector2f getPathTile() const;


    bool canPlaceTower(float x, float y) const;

    const std::vector<std::vector<char>>& getGrid() const;
    sf::Vector2f getTilePosition(float x, float y) const;

    void render(sf::RenderTarget* target, bool extend = false) const;
};
