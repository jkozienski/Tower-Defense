#pragma once
#include "ui/DesignSystem.h"

namespace ui {
class Playground {
    const UIAtlas& atlas;
    const sf::Font& font;
    int page=0, focus=-1, pressed=-1, sheet=0, selected=1, element=0;
    bool checked=true, modal=false;
    float volume=.65f;
    Point cursor{-1,-1};
    Scroll list;
    int count() const;
    Box bounds(int id) const;
    int hit() const;
    State state(int id, bool chosen=false) const;
    void activate(int id);
    void controls(const Canvas& c) const;
    void rewards(const Canvas& c) const;
    void browser(const Canvas& c) const;
    void style(const Canvas& c) const;
public:
    Playground(const UIAtlas& images, const sf::Font& face):atlas(images),font(face){}
    bool event(const sf::Event& e, const sf::RenderTarget& target);
    void cancel() { pressed=-1; cursor={-1,-1}; }
    void render(sf::RenderTarget& target) const;
};
}
