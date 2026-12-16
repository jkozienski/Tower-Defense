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
