#include "resources/WorldAtlas.h"
#include <array>
#include <charconv>
#include <istream>
#include <fstream>
#include <span>
#include <stdexcept>

namespace {
int number(std::string_view field) {
    int value{};
    const auto end = field.data() + field.size();
    const auto [next, error] = std::from_chars(field.data(), end, value);
    if (error != std::errc{} || next != end)
        throw std::invalid_argument("Invalid integer: " + std::string(field));
    return value;
}

// world.csv has a fixed, unquoted eight-column format.
void parseRow(std::string_view row, std::span<SpriteAtlas* const> sheets, int first) {
    std::array<std::string_view, 8> fields;
    for (std::size_t i = 0; i < fields.size() - 1; ++i) {
        const auto comma = row.find(',');
        if (comma == row.npos) throw std::invalid_argument("Expected eight fields");
        fields[i] = row.substr(0, comma);
        row.remove_prefix(comma + 1);
    }
    fields.back() = row;
    const int id = number(fields[0]);
    if (id < first || id-first >= static_cast<int>(sheets.size()))
        throw std::invalid_argument("Unknown sheet " + std::to_string(id));
    sheets[id - first]->add(std::string(fields[1]), {
        {number(fields[2]), number(fields[3]), number(fields[4]), number(fields[5])},
        {number(fields[6]), number(fields[7])}
    });
}
}

WorldAtlas::WorldAtlas(std::istream& manifest)
    : towers("assets/textures/world/world_01_towers.png"),
      traps("assets/textures/world/world_02_traps.png"),
      terrain("assets/textures/world/world_03_terrain_tileset.png"),
      vegetation("assets/textures/world/world_04_vegetation.png"),
      environment("assets/textures/world/world_05_environment.png"),
      structures("assets/textures/world/world_06_spawn_and_base.png"),
      undead("assets/textures/world/world_07_enemies_undead.png") {
    const std::array sheets{&towers, &traps, &terrain, &vegetation, &environment, &structures};
    std::string line;
    unsigned row = 0;
    while (std::getline(manifest, line)) {
        ++row;
        if (line.ends_with('\r')) line.pop_back();
        if (row == 1) {
            if (line != "sheet,name,x,y,width,height,anchorX,anchorY")
                throw std::runtime_error("world.csv: invalid header");
            continue;
        }
        try {
            parseRow(line, sheets, 1);
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error("world.csv:" + std::to_string(row) + ": " + error.what());
        }
    }
    if (manifest.bad() || !manifest.eof()) throw std::runtime_error("world.csv: read error");
    for (std::size_t i = 0; i < sheets.size(); ++i)
        if (sheets[i]->entries().empty())
            throw std::runtime_error("world.csv: missing sheet " + std::to_string(i + 1));
    std::ifstream frames("assets/textures/world/world_07_enemies_undead.csv");
    std::getline(frames,line);
    if (line.ends_with('\r')) line.pop_back();
    if (!frames || line != "sheet,name,x,y,width,height,anchorX,anchorY")
        throw std::runtime_error("Missing or invalid Hollow Legion manifest");
    const std::array enemySheets{&undead};
    while (std::getline(frames,line)) {
        if (line.ends_with('\r')) line.pop_back();
        parseRow(line,enemySheets,7);
    }
    if (!frames.eof() || undead.entries().size()!=576)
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
