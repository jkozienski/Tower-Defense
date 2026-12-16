#pragma once
#include "resources/SpriteAtlas.h"
#include <array>
#include <memory>

enum class Sheet { Panels, Buttons, Tabs, General, Combat, Elements, Cards, Progression, Hud, Decor };

class UIAtlas {
    std::array<std::unique_ptr<SpriteAtlas>,10> sheets;
public:
    UIAtlas();
    const SpriteAtlas& operator[](Sheet sheet) const {
        return *sheets.at(static_cast<std::size_t>(sheet));
    }
};
