#include "resources/TextureManager.h"

#include <stdexcept>
#include <fstream>

const WorldAtlas& TextureManager::getWorldAtlas() {
    // Load on the render thread. A failed construction leaves the cache empty.
    if (!world) {
        std::ifstream manifest("assets/textures/world/world.csv");
        if (!manifest) throw std::runtime_error("Cannot open assets/textures/world/world.csv");
        world.emplace(manifest);
    }
    return *world;
}

const UIAtlas& TextureManager::getUIAtlas() {
    if (!ui) ui.emplace();
    return *ui;
}

const sf::Font& TextureManager::getFont() {
    if (!fontLoaded) {
        if (!font.loadFromFile("assets/fonts/04B_30__.TTF")) throw std::runtime_error("Cannot load UI font");
        font.setSmooth(false);
        fontLoaded = true;
    }
    return font;
}

void TextureManager::loadTexture(const std::string& name, const std::string& filename) {
    auto [it, inserted] = textures.try_emplace(name);
    if (inserted && !it->second.loadFromFile(filename)) {
        textures.erase(it);
        throw std::runtime_error("Cannot load texture: " + filename);
    }
    if (inserted) it->second.setSmooth(false);
}

sf::Texture& TextureManager::getTexture(const std::string& name) {
    return textures.at(name);
}
