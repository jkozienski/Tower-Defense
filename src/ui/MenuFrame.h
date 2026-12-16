#pragma once
#include "ui/DesignSystem.h"

namespace ui {
inline void menuFrame(sf::RenderTarget& target,const Canvas& c,const char* title,const char* emblem) {
    target.clear(theme::ground);
    c.panel({86,66,1124,614});
    c.icon({Sheet::Decor,"banner"},{204,16,888,90});
    c.text({350,28,596,64},title,theme::title,theme::gold);
    for (float x : {321.f,975.f})
        c.icon({Sheet::General,emblem},{x-25,35,50,50});
    for (float x : {44.f,1252.f})
        c.icon({Sheet::Decor,"torch"},{x-41,273,82,150});
}

inline State pointerState(Box area,Point cursor) {
    if (!area.contains(cursor)) return State::Normal;
    return sf::Mouse::isButtonPressed(sf::Mouse::Left) ? State::Pressed : State::Hover;
}
}
