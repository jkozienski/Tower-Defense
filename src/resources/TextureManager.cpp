#include "resources/TextureManager.h"

#include <stdexcept>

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
