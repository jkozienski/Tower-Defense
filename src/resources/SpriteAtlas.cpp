#include "resources/SpriteAtlas.h"
#include <stdexcept>
#include <charconv>
#include <istream>
#include <array>

namespace {
int number(std::string_view field) {
    int value{};
    const auto end = field.data() + field.size();
    const auto [next, error] = std::from_chars(field.data(), end, value);
    if (error != std::errc{} || next != end)
        throw std::invalid_argument("Invalid integer: " + std::string(field));
    return value;
}

// Atlas manifests use a fixed, unquoted eight-column format.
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

void SpriteAtlas::loadManifest(std::istream& manifest, std::span<SpriteAtlas* const> sheets,
                               const std::string& label, int first) {
    std::string line;
    unsigned row = 0;
    while (std::getline(manifest, line)) {
        ++row;
        if (line.ends_with('\r')) line.pop_back();
        if (row == 1) {
            if (line != "sheet,name,x,y,width,height,anchorX,anchorY")
                throw std::runtime_error(label+": invalid header");
            continue;
        }
        try {
            parseRow(line, sheets, first);
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error(label+":" + std::to_string(row) + ": " + error.what());
        }
    }
    if (manifest.bad() || !manifest.eof()) throw std::runtime_error(label+": read error");
    for (std::size_t i = 0; i < sheets.size(); ++i)
        if (sheets[i]->entries().empty())
            throw std::runtime_error(label+": missing sheet " + std::to_string(i + std::size_t(first)));
}

SpriteAtlas::SpriteAtlas(const std::string& filename) {
    if (!sheet.loadFromFile(filename)) throw std::runtime_error("Cannot load atlas: " + filename);
    sheet.setSmooth(false);
    sheet.setRepeated(false);
}

void SpriteAtlas::add(std::string name, Region region) {
    const auto& r = region.rect;
    const auto size = sf::Vector2i(sheet.getSize());
    if (name.empty() || r.left < 0 || r.top < 0 || r.width <= 0 || r.height <= 0 ||
        r.width > size.x - r.left || r.height > size.y - r.top)
        throw std::invalid_argument("Invalid atlas region: " + name);
    if (!sf::IntRect(0, 0, r.width, r.height).contains(region.anchor))
        throw std::invalid_argument("Anchor outside region: " + name);
    if (!regions.emplace(name, region).second)
        throw std::invalid_argument("Duplicate atlas region: " + name);
}

const SpriteAtlas::Region& SpriteAtlas::at(std::string_view name) const {
    const auto it = regions.find(name);
    if (it == regions.end()) throw std::out_of_range("Unknown atlas region: " + std::string(name));
    return it->second;
}

sf::Sprite SpriteAtlas::sprite(std::string_view name) const {
    const auto& region = at(name);
    sf::Sprite result(sheet, region.rect);
    result.setOrigin(sf::Vector2f(region.anchor));
    return result;
}
