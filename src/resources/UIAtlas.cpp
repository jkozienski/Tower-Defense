#include "resources/UIAtlas.h"
#include <fstream>

UIAtlas::UIAtlas() {
    constexpr std::array files{
        "sheet_01_panels_and_frames.png","sheet_02_buttons_riveted.png",
        "sheet_03_tabs_and_item_slots.png","sheet_04_general_ui_icons.png",
        "sheet_05_combat_and_statistics_icons.png","sheet_06_elements_and_status_effects.png",
        "sheet_07_roguelite_upgrade_cards.png","sheet_08_permanent_progression.png",
        "sheet_09_gameplay_hud.png","sheet_10_logo_and_decorations.png"
    };
    const std::string root = "assets/textures/ui/atlas/";
    std::array<SpriteAtlas*,files.size()> targets{};
    for (std::size_t i=0;i<files.size();++i) {
        sheets[i] = std::make_unique<SpriteAtlas>(root+files[i]);
        targets[i] = sheets[i].get();
    }
    std::ifstream csv(root+"ui.csv");
    SpriteAtlas::loadManifest(csv,targets,"ui.csv");
}
