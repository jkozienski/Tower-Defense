#pragma once
#include "core/State.h"
#include "game/Progression.h"

class PowerUpsState final : public State {
    meta::Profile& profile;
    meta::Tab tab = meta::Tab::Offense;
    bool confirming = false;
public:
    PowerUpsState(sf::RenderWindow*,TextureManager*,SoundManager*,meta::Profile&);
    void updateKeybinds(const float&) override {}
    void update(const float&) override { updateMousePos(); }
    void handleInput(sf::Event&) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
