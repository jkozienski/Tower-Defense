#pragma once
#include "game/Balance.h"
#include <SFML/Graphics.hpp>

namespace art {
inline sf::Color tint(Element element) {
    switch (element) {
    case Element::Fire: return {255,135,44};
    case Element::Ice: return {112,218,255};
    case Element::Poison: return {159,235,66};
    case Element::Lightning: return {206,158,255};
    default: return sf::Color::White;
    }
}

inline void rect(sf::VertexArray& mesh, sf::Vector2f pos, float w, float h, sf::Color color) {
    const float x = std::round(pos.x), y = std::round(pos.y);
    mesh.append({{x,y},color});
    mesh.append({{x+w,y},color});
    mesh.append({{x+w,y+h},color});
    mesh.append({{x,y+h},color});
}

inline void badge(sf::VertexArray& mesh, sf::Vector2f center, Element e, float pixel) {
    const char* mask = "";
    switch (e) {
    case Element::Fire: mask = "  #  " "  ## " "# ## " "#####" " ### "; break;
    case Element::Ice: mask = "  #  " "# # #" " ### " "# # #" "  #  "; break;
    case Element::Poison: mask = " ### " "#####" "# # #" " ### " " # # "; break;
    case Element::Lightning: mask = "  ## " " ##  " "#####" "  ## " " ##  "; break;
    default: return;
    }
    for (int i=0;i<25;++i)
        if (mask[i]=='#') rect(mesh,center+sf::Vector2f((float(i%5)-2.5f)*pixel,
            (float(i/5)-2.5f)*pixel),pixel,pixel,tint(e));
}
}
