#pragma once
#include "core/State.h"
#include "ui/MenuUI.h"
#include <filesystem>
#include <ranges>

class HighScoresState : public State {
private:
    std::unique_ptr<MenuUI> returnButton;
    std::vector<std::tuple<std::string, int, int, int>> highScores;
    sf::Text mainText;
    std::vector<sf::Text> rows;
    void prepareRows();

    void loadAndSortScores();
public:
    HighScoresState(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager);
    virtual ~HighScoresState();

    void initMainText();

    void updateKeybinds(const float& dt) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
