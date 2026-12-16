#include "resources/WorldAtlas.h"
#include <array>
#include <charconv>
#include <istream>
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
void parseRow(std::string_view row, const std::array<SpriteAtlas*, 6>& sheets) {
    std::array<std::string_view, 8> fields;
    for (std::size_t i = 0; i < fields.size() - 1; ++i) {
        const auto comma = row.find(',');
        if (comma == row.npos) throw std::invalid_argument("Expected eight fields");
        fields[i] = row.substr(0, comma);
        row.remove_prefix(comma + 1);
    }
    fields.back() = row;
    const int id = number(fields[0]);
    if (id < 1 || id > static_cast<int>(sheets.size()))
        throw std::invalid_argument("Unknown sheet " + std::to_string(id));
    sheets[id - 1]->add(std::string(fields[1]), {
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
      structures("assets/textures/world/world_06_spawn_and_base.png") {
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
            parseRow(line, sheets);
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error("world.csv:" + std::to_string(row) + ": " + error.what());
        }
    }
    if (manifest.bad() || !manifest.eof()) throw std::runtime_error("world.csv: read error");
    for (std::size_t i = 0; i < sheets.size(); ++i)
        if (sheets[i]->entries().empty())
            throw std::runtime_error("world.csv: missing sheet " + std::to_string(i + 1));
}
