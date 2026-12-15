#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include <regex>

class GameOverState : public State {
    friend struct GameTests;
private:
    std::unique_ptr<MenuUI> quitButton;
    int score;
    sf::Text gameOverText;
    sf::Text namePromptText;
    sf::Text playerNameText;
    sf::Text durationText, crystalsText;

    std::string playerName;
    int minutes;
    int seconds;
    bool isValidPlayerName(const std::string& name);
    void savePlayerScore(const std::string& name) const;
public:
    GameOverState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio, int finalScore, int elapsedMinutes, int elapsedSeconds, std::uint64_t crystals = 0);
    virtual ~GameOverState();

    void updateKeybinds(const float& dt) override;
    void handleInput(sf::Event& event) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
