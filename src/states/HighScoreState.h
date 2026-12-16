#pragma once
#include "core/State.h"
#include <array>
#include <tuple>

class HighScoresState : public State {
    friend struct GameTests;
    const sf::FloatRect returnButton{856,592,310,64};
    std::vector<std::tuple<std::string,int,int,int>> highScores;
    std::vector<std::array<std::string,4>> rows;
    void loadAndSortScores();
public:
    HighScoresState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio);
    void updateKeybinds(const float& dt) override;
    void update(const float& dt) override;
    void render(sf::RenderTarget* target = nullptr) override;
};
