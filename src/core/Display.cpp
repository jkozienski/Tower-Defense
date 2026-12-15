#include "core/Display.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>

Display::Display(sf::RenderWindow& target, std::filesystem::path path)
    : window(target), desktop(sf::VideoMode::getDesktopMode()), file(std::move(path)) {
    // Capture the original desktop before entering exclusive fullscreen.
    for (auto mode : sf::VideoMode::getFullscreenModes()) {
        if (mode.bitsPerPixel == desktop.bitsPerPixel && mode.width && mode.height)
            modes.push_back(mode);
    }
    if (modes.empty()) modes.push_back(desktop);
    confirmed = defaults();
    if (file.empty()) return;
    std::ifstream input(file);
    int mode;
    auto loaded = defaults();
    if (input >> mode >> loaded.resolution.width >> loaded.resolution.height >> loaded.vsync >> loaded.limit) {
        loaded.mode = static_cast<DisplayMode>(mode);
        if (loaded.mode == DisplayMode::Borderless) loaded.resolution = desktop;
        if (valid(loaded)) confirmed = loaded;
    }
}

bool Display::valid(const DisplaySettings& s) const {
    if (std::find(limits.begin(),limits.end(),s.limit) == limits.end()) return false;
    if (s.mode == DisplayMode::Borderless) return s.resolution == desktop;
    if (s.mode != DisplayMode::Windowed && s.mode != DisplayMode::Fullscreen) return false;
    return std::find(modes.begin(),modes.end(),s.resolution) != modes.end();
}

void Display::fitView(sf::RenderTarget& target) {
    const auto pixels = target.getSize();
    if (!pixels.x || !pixels.y) return;
    sf::View view(sf::FloatRect(0,0,1296,720));
    const auto size = sf::Vector2f(pixels);
    const auto scale = std::min(size.x/1296.f, size.y/720.f);
    const auto width = 1296.f*scale/size.x, height = 720.f*scale/size.y;
    view.setViewport({(1-width)/2, (1-height)/2, width, height});
    target.setView(view);
}

bool Display::set(const DisplaySettings& s, bool recreate) {
    if (recreate) {
        const auto style = s.mode == DisplayMode::Windowed ? sf::Style::Titlebar | sf::Style::Close :
                           s.mode == DisplayMode::Fullscreen ? sf::Style::Fullscreen : sf::Style::None;
        window.create(s.resolution,"Tower Defense - JKozienski",style);
        if (!window.isOpen()) return false;
        // SFML can leave a window open even when the OS declined a mode switch.
        if (s.mode == DisplayMode::Fullscreen && sf::VideoMode::getDesktopMode() != s.resolution)
            return false;
        if (s.mode == DisplayMode::Borderless) window.setPosition({0,0});
        if (icon.getPixelsPtr()) window.setIcon(icon.getSize().x,icon.getSize().y,icon.getPixelsPtr());
        fitView(window);
        window.setKeyRepeatEnabled(false);
    }
    window.setVerticalSyncEnabled(s.vsync);
    window.setFramerateLimit(s.limit);
    current = s;
    return true;
}

void Display::open() {
    icon.loadFromFile("assets/textures/ui/GameIcon.png");
    if (!set(confirmed,true)) {
        confirmed = defaults();
        if (!set(confirmed,true)) throw std::runtime_error("Cannot open game window");
    }
}

bool Display::save() const {
    if (file.empty()) return true;
    std::ofstream output(file);
    output << static_cast<int>(current.mode) << ' ' << current.resolution.width << ' '
           << current.resolution.height << ' ' << current.vsync << ' ' << current.limit << '\n';
    output.close();
    return !!output;
}

bool Display::apply(DisplaySettings candidate) {
    if (pending) return false;
    if (candidate.mode == DisplayMode::Borderless) candidate.resolution = desktop;
    if (!valid(candidate)) return false;
    const bool changed = candidate.mode != confirmed.mode || candidate.resolution != confirmed.resolution;
    if (!set(candidate,changed)) {
        open();
        return false;
    }
    if (!changed) return keep();
    pending = true;
    timer.restart();
    return true;
}

int Display::secondsLeft() const {
    return std::max(0,timeout - timer.getElapsedTime().asMilliseconds()/1000);
}

bool Display::keep() {
    if ((pending && !secondsLeft()) || !save()) {
        revert();
        return false;
    }
    confirmed = current;
    pending = false;
    return true;
}

void Display::revert() {
    const bool recreate = pending;
    pending = false;
    if (!set(confirmed,recreate)) open();
}
