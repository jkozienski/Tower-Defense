#pragma once
#include "core/State.h"

class MainMenu : public State {
    int hovered = -1;
    int pressed = -1;
    int focus = -1;
    void activate(int index);

public:
    using State::State;
    void handleInput(sf::Event& event) override;
    void updateKeybinds(const float&) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
