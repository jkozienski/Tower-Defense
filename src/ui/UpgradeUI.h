#pragma once
#include "game/UpgradeDraft.h"

class UpgradeUI {
    TextureManager& assets;
    const sf::Font& font;
    static sf::FloatRect cardBox(std::size_t index, std::size_t count);
    void panel(sf::RenderTarget& out, sf::FloatRect box, sf::Color border) const;
    void label(sf::RenderTarget& out, const std::string& value, float x, float y,
               unsigned pixels, sf::Color color = sf::Color::White) const;
public:
    explicit UpgradeUI(TextureManager& textures) : assets(textures), font(textures.getFont()) {}
    bool click(sf::Vector2f pos, UpgradeDraft& draft, const UpgradeDraft::Towers& towers) const;
    void render(sf::RenderTarget& out, sf::Vector2f cursor, const UpgradeDraft& draft,
                const UpgradeDraft::Towers& towers, const Player& player, int pending, bool globals) const;
};
