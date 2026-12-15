#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include <filesystem>
#include <ranges>

class HighScoresState : public State {
    friend struct GameTests;
private:
    std::unique_ptr<MenuUI> returnButton;
    std::vector<std::tuple<std::string, int, int, int>> highScores;
    sf::Text mainText;
    std::vector<sf::Text> rows;
    void prepareRows();

    void loadAndSortScores();
public:
    HighScoresState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio);
    virtual ~HighScoresState();

    void initMainText();

    void updateKeybinds(const float& dt) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
