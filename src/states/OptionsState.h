#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"

class OptionsState : public State {
private:
    std::unique_ptr<MenuUI> returnButton;
    std::unique_ptr<MenuUI> volumeUpButton;
    std::unique_ptr<MenuUI> volumeDownButton;
    sf::Font font;
    sf::Text audioText;
    sf::Text optionText;

    float volumeLevel ;

    void initFont();
    void initAudioText();

    void initOptionText();

public:
    OptionsState(sf::RenderWindow* window, std::stack<State*>* states, TextureManager* textureManager, SoundManager* soundManager);
    virtual ~OptionsState();

    void endState() override;
    void updateKeybinds(const float& dt) override;
    void drawBackGround();
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
