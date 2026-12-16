#pragma once

#include "resources/WorldAtlas.h"
#include <optional>
#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <string>
#include <iostream>
#include <filesystem>

class TextureManager {
public:
    const sf::Font& getFont();
    const WorldAtlas& getWorldAtlas();
    void loadTexture(const std::string& name, const std::string& filename);
    sf::Texture& getTexture(const std::string& name);

private:
    std::optional<WorldAtlas> world;
    sf::Font font;
    bool fontLoaded = false;
    std::unordered_map<std::string, sf::Texture> textures;
};
