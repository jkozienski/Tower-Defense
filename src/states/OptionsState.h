#pragma once
#include "core/State.h"
#include "core/Display.h"
#include <optional>

class OptionsState : public State {
    friend struct GameTests;
    Display& display;
    DisplaySettings draft;
    std::vector<MenuUI> controls;
    std::vector<sf::Text> captions;
    MenuUI keep, revert;
    sf::Text message;
    std::optional<sf::Vector2f> click;
    bool escape = false;
    float volume;
    void refresh();
    void change(int row, int direction);
    void status(const std::string& value);
    void activate(sf::Vector2f point);
public:
    OptionsState(sf::RenderWindow* target, TextureManager* textures, SoundManager* audio, Display& settings);
    void handleInput(sf::Event& e) override;
    void updateKeybinds(const float&) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
