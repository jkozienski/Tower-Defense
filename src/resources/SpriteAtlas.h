#pragma once

#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <map>
#include <string>
#include <string_view>

// One texture per sheet. Sprites borrow it and keep independent transforms.
class SpriteAtlas {
public:
    struct Region {
        sf::IntRect rect;
        sf::Vector2i anchor; // relative to rect, in source pixels
    };

    explicit SpriteAtlas(const std::string& filename);
    SpriteAtlas(const SpriteAtlas&) = delete;
    SpriteAtlas& operator=(const SpriteAtlas&) = delete;

    void add(std::string name, Region region);
    const Region& at(std::string_view name) const;
    sf::Sprite sprite(std::string_view name) const;
    const sf::Texture& texture() const { return sheet; }
    const auto& entries() const { return regions; }

private:
    sf::Texture sheet;
    std::map<std::string, Region, std::less<>> regions;
};
