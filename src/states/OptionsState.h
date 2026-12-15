#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"

class OptionsState : public State {
private:
    std::unique_ptr<MenuUI> returnButton;
    std::unique_ptr<MenuUI> volumeUpButton;
    std::unique_ptr<MenuUI> volumeDownButton;
    sf::Text audioText;
    sf::Text optionText;

    float volumeLevel ;

    void initAudioText();

    void initOptionText();

public:
    OptionsState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager);
    virtual ~OptionsState();

    void updateKeybinds(const float& dt) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
