#pragma once
#include "resources/UIAtlas.h"
#include <SFML/Graphics.hpp>
#include <algorithm>

namespace ui {
using Box = sf::FloatRect;
using Point = sf::Vector2f;
namespace theme {
inline const sf::Color ink{24,15,19}, ground{29,23,29}, gold{255,209,71},
    paper{255,236,191}, muted{190,158,132}, good{153,226,76}, bad{248,100,74};
inline const std::array rarity{sf::Color(220,215,211),sf::Color(93,187,255),sf::Color(227,110,255)};
inline const std::array elements{sf::Color(255,131,64),sf::Color(109,214,255),
                                 sf::Color(255,222,84),sf::Color(156,226,72)};
constexpr std::array iconSizes{24.f,36.f,48.f};
constexpr unsigned caption=13, body=17, heading=22, title=32;
constexpr float gap=12, padding=24, outline=2;
}
enum class State { Normal, Hover, Pressed, Selected, Disabled, Focus };
enum class Tone { Wood, Gold, Green, Red };
enum class Rarity { Common, Rare, Epic };
struct Icon { Sheet sheet; std::string_view name; };

struct Scroll {
    int first = 0;
    void move(int delta, int count, int visible) {
        first = std::clamp(first+delta,0,std::max(0,count-visible));
    }
};

class Canvas {
    sf::RenderTarget& out;
    const UIAtlas& atlas;
    const sf::Font& font;
    void stretch(Icon id, Box box, sf::Color tint=sf::Color::White) const;
public:
    Canvas(sf::RenderTarget& target, const UIAtlas& images, const sf::Font& face)
        : out(target), atlas(images), font(face) {}
    void text(Box box, const sf::String& value, unsigned size=theme::body,
              sf::Color color=theme::paper, bool left=false) const;
    void icon(Icon id, Box box, sf::Color tint=sf::Color::White) const;
    void panel(Box box, float edge=theme::padding) const;
    void header(Box box, const sf::String& title) const;
    void button(Box box, const sf::String& value, Tone tone, State state) const;
    void iconButton(Box box, Icon id, State state) const;
    void tab(Box box, const sf::String& value, State state) const;
    void slot(Box box, Icon id, State state) const;
    void check(Box box, bool checked, State state) const;
    void progress(Box box, float value, sf::Color color=theme::good) const;
    void health(Box box, int current, int maximum) const;
    void divider(Box box) const;
    void badge(Box box, const sf::String& value) const;
    void slider(Box box, float value, State state) const;
    static float sliderValue(Box box, float x);
    void tooltip(Point point, const sf::String& title, const sf::String& detail) const;
    void counter(Box box, Icon id, int value) const;
    void cardFrame(Box box, Rarity rarity, State state) const;
    void card(Box box, Rarity rarity, Icon id, const sf::String& name,
              const sf::String& effect, State state) const;
    void modal(Box box, const sf::String& title, const sf::String& message) const;
    void scroll(Box box, const Scroll& scroll, int count, int visible) const;
};
}
