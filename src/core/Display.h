#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <vector>

enum class DisplayMode { Windowed, Borderless, Fullscreen };

struct DisplaySettings {
    DisplayMode mode = DisplayMode::Borderless;
    sf::VideoMode resolution;
    bool vsync = false;
    unsigned limit = 0;
    bool operator==(const DisplaySettings&) const = default;
};

class Display {
    friend struct GameTests;
    sf::RenderWindow& window;
    sf::Image icon;
    const sf::VideoMode desktop;
    std::vector<sf::VideoMode> modes;
    std::filesystem::path file;
    DisplaySettings confirmed, current;
    sf::Clock timer;
    bool pending = false;
    bool valid(const DisplaySettings& settings) const;
    bool set(const DisplaySettings& settings, bool recreate);
    bool save() const;
public:
    static constexpr int timeout = 15;
    static constexpr std::array<unsigned,7> limits{30,60,120,144,165,240,0};
    Display(sf::RenderWindow& target, std::filesystem::path path);
    void open();
    const auto& resolutions() const { return modes; }
    DisplaySettings defaults() const { return {DisplayMode::Borderless,desktop,false,0}; }
    const DisplaySettings& settings() const { return current; }
    bool apply(DisplaySettings candidate);
    bool keep();
    void revert();
    bool confirming() const { return pending; }
    int secondsLeft() const;
    static void fitView(sf::RenderTarget& target);
};
