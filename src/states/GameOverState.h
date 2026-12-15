#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include <regex>

class GameOverState : public State {
private:
    std::unique_ptr<MenuUI> quitButton;
    int score;
    sf::Font font;
    sf::Text gameOverText;
    sf::Text namePromptText;
    sf::Text playerNameText;
    sf::Text durationText;

    std::string playerName;
    sf::Sprite background;
    int minutes;
    int seconds;
    bool isValidPlayerName(const std::string& name);
    void savePlayerScore(const std::string& name, int score,int minutes, int seconds);
public:
    GameOverState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager, int finalScore, int minutes, int seconds);
    virtual ~GameOverState();

    void updateKeybinds(const float& dt) override;
    void handleInput(sf::Event& event) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
