#pragma once
#include <SFML/Graphics.hpp>

void drawWoodPanel(sf::RenderTarget& out, const sf::Texture& texture, sf::FloatRect box, sf::Color border);

class MenuUI {
    enum class Effect { Normal, Hover, Pressed, Disabled };
    Effect effect = Effect::Normal;
    sf::FloatRect area;
    sf::Text text;
    sf::Color normal;
    unsigned size;
    void restyle(Effect next);

public:
    MenuUI(const sf::Font& font, sf::FloatRect bounds, sf::String label,
           unsigned pixels = 48, sf::Color color = sf::Color::Black);
    void setLabel(const sf::String& label);
    void setEnabled(bool enabled);
    bool contains(sf::Vector2f pos) const { return effect != Effect::Disabled && area.contains(pos); }
    bool isPressed() const { return effect == Effect::Pressed; }
    bool isHovered() const { return effect == Effect::Hover; }
    void update(sf::Vector2f pos, bool down = sf::Mouse::isButtonPressed(sf::Mouse::Left));
    void render(sf::RenderTarget* target) const { target->draw(text); }
};
