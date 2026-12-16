#pragma once

#include "resources/SpriteAtlas.h"
#include <iosfwd>
#include <array>

struct WorldAtlas {
    explicit WorldAtlas(std::istream& manifest);

    SpriteAtlas towers;
    SpriteAtlas traps;
    SpriteAtlas terrain;
    SpriteAtlas vegetation;
    SpriteAtlas environment;
    SpriteAtlas structures;
    SpriteAtlas undead;
    // Each entry starts a verified 24-frame row, in E/S/W/N order.
    using Directions = std::array<SpriteAtlas::Region,4>;
    Directions runner, warrior, knight;
};
