#pragma once

#include "resources/SpriteAtlas.h"
#include <iosfwd>

struct WorldAtlas {
    explicit WorldAtlas(std::istream& manifest);

    SpriteAtlas towers;
    SpriteAtlas traps;
    SpriteAtlas terrain;
    SpriteAtlas vegetation;
    SpriteAtlas environment;
    SpriteAtlas structures;
};
