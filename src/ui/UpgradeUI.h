#pragma once
#include "game/UpgradeDraft.h"

class UpgradeUI {
    TextureManager& assets;
    std::optional<std::size_t> inspected;
    std::optional<sf::FloatRect> dismissed;
    std::size_t page = 0;
    static constexpr std::size_t pageSize = 3;
    void renderStats(sf::RenderTarget& out, const Tower& tower, std::size_t index) const;
    const sf::Font& font;
    static sf::FloatRect cardBox(std::size_t index, std::size_t count);
    void label(sf::RenderTarget& out, const std::string& value, float x, float y,
               unsigned pixels, sf::Color color = sf::Color::White) const;
public:
    explicit UpgradeUI(TextureManager& textures) : assets(textures), font(textures.getFont()) {}
    void updateHover(sf::Vector2f cursor) {
        if (dismissed && !dismissed->contains(cursor)) dismissed.reset();
    }
    bool selected(std::size_t index) const { return inspected == index; }
    bool inspecting() const { return inspected.has_value(); }
    void closeStats() { inspected.reset(); page = 0; }
    bool inspect(sf::Vector2f pos, const UpgradeDraft::Towers& towers);
    bool click(sf::Vector2f pos, UpgradeDraft& draft, const UpgradeDraft::Towers& towers) const;
    void render(sf::RenderTarget& out, sf::Vector2f cursor, const UpgradeDraft& draft,
                const UpgradeDraft::Towers& towers, const Player& player, int pending, bool globals) const;
};
