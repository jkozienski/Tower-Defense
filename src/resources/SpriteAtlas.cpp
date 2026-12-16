#include "resources/SpriteAtlas.h"
#include <stdexcept>

SpriteAtlas::SpriteAtlas(const std::string& filename) {
    if (!sheet.loadFromFile(filename)) throw std::runtime_error("Cannot load atlas: " + filename);
    sheet.setSmooth(false);
    sheet.setRepeated(false);
}

void SpriteAtlas::add(std::string name, Region region) {
    const auto& r = region.rect;
    const auto size = sf::Vector2i(sheet.getSize());
    if (name.empty() || r.left < 0 || r.top < 0 || r.width <= 0 || r.height <= 0 ||
        r.width > size.x - r.left || r.height > size.y - r.top)
        throw std::invalid_argument("Invalid atlas region: " + name);
    if (!sf::IntRect(0, 0, r.width, r.height).contains(region.anchor))
        throw std::invalid_argument("Anchor outside region: " + name);
    if (!regions.emplace(name, region).second)
        throw std::invalid_argument("Duplicate atlas region: " + name);
}

const SpriteAtlas::Region& SpriteAtlas::at(std::string_view name) const {
    const auto it = regions.find(name);
    if (it == regions.end()) throw std::out_of_range("Unknown atlas region: " + std::string(name));
    return it->second;
}

sf::Sprite SpriteAtlas::sprite(std::string_view name) const {
    const auto& region = at(name);
    sf::Sprite result(sheet, region.rect);
    result.setOrigin(sf::Vector2f(region.anchor));
    return result;
}
