#pragma once
#include "core/State.h"
#include "core/Display.h"
#include <optional>

class OptionsState : public State {
    friend struct GameTests;
    Display& display;
    DisplaySettings draft;
    // Five rows of previous/value/next, then defaults, apply and return.
    std::array<sf::FloatRect,18> controls;
    const sf::FloatRect keep{370,370,254,64}, revert{672,370,254,64};
    std::string message;
    std::optional<sf::Vector2f> click;
    bool escape = false;
    bool dragging = false;
    float volume;
    bool canResize() const;
    void setSlider(float x);
    void change(int row, int direction);
    void activate(sf::Vector2f point);
public:
    OptionsState(sf::RenderWindow* target, TextureManager* textures, SoundManager* audio, Display& settings);
    void handleInput(sf::Event& e) override;
    void updateKeybinds(const float&) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
