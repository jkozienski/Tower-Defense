#include "resources/WorldAtlas.h"
#include <array>
#include <fstream>
#include <stdexcept>

WorldAtlas::WorldAtlas(std::istream& manifest)
    : towers("assets/textures/world/world_01_towers.png"),
      traps("assets/textures/world/world_02_traps.png"),
      terrain("assets/textures/world/world_03_terrain_tileset.png"),
      vegetation("assets/textures/world/world_04_vegetation.png"),
      environment("assets/textures/world/world_05_environment.png"),
      structures("assets/textures/world/world_06_spawn_and_base.png"),
      undead("assets/textures/world/world_07_enemies_undead.png") {
    const std::array sheets{&towers, &traps, &terrain, &vegetation, &environment, &structures};
    SpriteAtlas::loadManifest(manifest,sheets,"world.csv");
    std::ifstream frames("assets/textures/world/world_07_enemies_undead.csv");
    const std::array enemySheets{&undead};
    SpriteAtlas::loadManifest(frames,enemySheets,"world_07_enemies_undead.csv",7);
    if (undead.entries().size()!=576)
        throw std::runtime_error("Incomplete Hollow Legion manifest");

    auto rows = [&](const std::string& model) {
        Directions result;
        constexpr std::array directions{"east","south","west","north"};
        for (std::size_t d=0; d<directions.size(); ++d) {
            const auto prefix = model+"_"+directions[d]+"_";
            auto& first = result[d];
            first = undead.at(prefix+"idle_0");
            auto expected = first.rect;
            for (const auto& [state,count] : {std::pair{"idle",4},{"walk",6},{"attack",6},{"hit",2},{"death",6}}) {
                for (int i=0; i<count; ++i) {
                    const auto& frame = undead.at(prefix+state+"_"+std::to_string(i));
                    if (frame.rect!=expected || frame.anchor!=first.anchor)
                        throw std::runtime_error("Misaligned animation: "+prefix+state);
                    expected.left += expected.width;
                }
            }
        }
        return result;
    };
    runner = rows("bone_runner");
    warrior = rows("skeleton_warrior");
    knight = rows("fallen_knight");
}
