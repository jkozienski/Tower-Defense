#include "ui/FloatingDamageText.h"
#include <algorithm>
#include <cmath>

void FloatingDamageText::setEnabled(bool value) {
    visible = value;
    if (!visible) {
        for (auto& slot : pool) slot.age = lifetime;
        cursor = 0;
    }
}

void FloatingDamageText::report(sf::Vector2f pos, int amount, DamageKind kind) {
    if (!visible || amount <= 0) return;
    auto value = std::to_string(amount/100);
    if (amount%100) {
        value += '.';
        value += static_cast<char>('0' + amount/10%10);
        if (amount%10) value += static_cast<char>('0' + amount%10);
    }
    emit(pos,value,kind,false);
}

void FloatingDamageText::reaction(sf::Vector2f pos, Reaction kind) {
    if (!visible || kind == Reaction::None) return;
    static constexpr const char* names[] = {"","SHATTER!","TOXIC EXPLOSION!","SUPERCONDUCT!",
        "OVERLOAD!","THERMAL SHOCK!","TOXIC CHAIN!","FROST VENOM!"};
    emit(pos-sf::Vector2f(0,35),names[static_cast<int>(kind)],DamageKind::Reaction,true);
}

void FloatingDamageText::emit(sf::Vector2f pos, std::string value, DamageKind kind, bool banner) {
    // Equal lifetimes let the ring reuse the oldest label first.
    if (pool.empty()) pool.resize(limit);
    auto& slot = pool[cursor];
    cursor = (cursor+1) % limit;
    slot.age = 0;
    auto& text = slot.text;
    const bool critical = kind == DamageKind::Critical;
    if (critical) value += '!';
    text.setFont(font);
    text.setCharacterSize(banner ? 17u : critical ? 32u : 22u);
    text.setString(value);
    text.setOutlineThickness(critical ? 3.f : 2.f);
    text.setOutlineColor({32,19,16});
    switch (kind) {
        case DamageKind::Standard: text.setFillColor(sf::Color::White); break;
        case DamageKind::Critical: text.setFillColor({255,224,51}); break;
        case DamageKind::Poison: text.setFillColor({108,255,86}); break;
        case DamageKind::Reaction: text.setFillColor({255,208,99}); break;
        case DamageKind::Lightning: text.setFillColor({197,145,255}); break;
        case DamageKind::Burning:
        case DamageKind::Explosion: text.setFillColor({255,152,59}); break;
        case DamageKind::Structure: text.setFillColor({255,69,69}); break;
    }
    const auto bounds = text.getLocalBounds();
    text.setOrigin(std::round(bounds.left+bounds.width/2),std::round(bounds.top+bounds.height));
    const float x = pos.x + std::uniform_real_distribution<float>(-14,14)(random);
    slot.startY = std::round(pos.y - std::uniform_real_distribution<float>(13,23)(random));
    const float margin = bounds.width/2+5;
    text.setPosition(std::round(banner ? std::clamp(x,margin,1296.f-margin) : x),slot.startY);
}

void FloatingDamageText::update(float dt) {
    if (!visible) return;
    for (auto& slot : pool) {
        if (slot.age >= lifetime) continue;
        slot.age += dt;
        if (slot.age >= lifetime) continue;
        const float t = slot.age/lifetime;
        auto& text = slot.text;
        text.setPosition(text.getPosition().x,std::round(slot.startY-42*t));
        auto fill = text.getFillColor(), edge = text.getOutlineColor();
        fill.a = edge.a = static_cast<sf::Uint8>(255.f*std::min(1.f,(1.f-t)*1.5f));
        text.setFillColor(fill);
        text.setOutlineColor(edge);
    }
}

void FloatingDamageText::render(sf::RenderTarget& target) const {
    if (!visible) return;
    for (const auto& slot : pool)
        if (slot.age < lifetime) target.draw(slot.text);
}
