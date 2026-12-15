#include "resources/TextureManager.h"

namespace fs = std::filesystem;

void TextureManager::loadTexture(const std::string& name, const std::string& filename) {
    sf::Texture texture;
    if (fs::exists(filename)) {
        if (texture.loadFromFile(filename)) {
            textures[name] = texture;
        }
        else {
            std::cerr << "Nie zaladowano tekstury: " << filename << std::endl;
        }
    }
    else {
        std::cerr << "Nie znaleziono pliku: " << filename << std::endl;
    }
}

sf::Texture& TextureManager::getTexture(const std::string& name) {
    return textures.at(name);
}
