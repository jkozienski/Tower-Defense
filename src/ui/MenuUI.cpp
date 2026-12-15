#include "ui/MenuUI.h"
#include <cmath>

MenuUI::MenuUI(const sf::Font& font, sf::FloatRect bounds, sf::String label,
               unsigned pixels, sf::Color color)
    : area(bounds), text(label, font, pixels), normal(color), size(pixels) {
    restyle(Effect::Normal);
}

void MenuUI::setLabel(const sf::String& label) {
    text.setString(label);
    restyle(effect);
}

void MenuUI::setEnabled(bool enabled) {
    restyle(enabled ? Effect::Normal : Effect::Disabled);
}

void MenuUI::restyle(Effect next) {
    effect = next;
    sf::Color color = normal;
    if (effect == Effect::Hover) color = {102, 255, 83};
    if (effect == Effect::Pressed) color = sf::Color::Green;
    if (effect == Effect::Disabled) color = {181, 154, 134};
    text.setFillColor(color);
    unsigned pixels = size + (effect == Effect::Hover ? 2u : 0u);
    text.setCharacterSize(pixels);
    auto bounds = text.getLocalBounds();
    while (pixels > 12 && (bounds.width > area.width - 8 || bounds.height > area.height - 4)) {
        text.setCharacterSize(--pixels);
        bounds = text.getLocalBounds();
    }
    // Keep the hit area fixed when the label changes size on hover.
    text.setPosition(std::round(area.left + (area.width - bounds.width)/2 - bounds.left),
                     std::round(area.top + (area.height - bounds.height)/2 - bounds.top)
                     + (effect == Effect::Pressed ? 2.f : 0.f));
}

void MenuUI::update(sf::Vector2f pos, bool down) {
    if (effect == Effect::Disabled) return;
    auto next = !contains(pos) ? Effect::Normal : down ? Effect::Pressed : Effect::Hover;
    if (next != effect) restyle(next);
}

void drawWoodPanel(sf::RenderTarget& out, const sf::Texture& texture, sf::FloatRect box, sf::Color border) {
    sf::RectangleShape frame({box.width,box.height});
    frame.setPosition(box.left,box.top);
    frame.setFillColor(border);
    frame.setOutlineThickness(4);
    frame.setOutlineColor({30,18,16});
    out.draw(frame);
    // Tile a strip of the existing wooden HUD without stretching the grain.
    for (int y = 6; y < static_cast<int>(box.height)-6; y += 144) {
        const int h = std::min(144,static_cast<int>(box.height)-6-y);
        sf::Sprite wood(texture,{0,540,static_cast<int>(box.width)-12,h});
        wood.setPosition(box.left+6,box.top+static_cast<float>(y));
        out.draw(wood);
    }
}
