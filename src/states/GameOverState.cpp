#include <fstream>
#include "states/GameOverState.h"

GameOverState::GameOverState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio, int finalScore, int elapsedMinutes, int elapsedSeconds, std::uint64_t crystals)
    : State(renderWindow, texturesIn, audio) {
    const sf::Vector2f viewport(window->getView().getSize());

    prepareBackground("GameOver");
    score = finalScore;
    crystalsText = sf::Text("Crystal Points earned  +"+std::to_string(crystals)+" CP",font,24);
    crystalsText.setFillColor({124,238,255});
    crystalsText.setOutlineThickness(3);
    crystalsText.setOutlineColor({42,23,20});
    crystalsText.setPosition((viewport.x-crystalsText.getLocalBounds().width)/2,185);

    gameOverText.setFont(font);
    gameOverText.setString("Game Over!");
    gameOverText.setCharacterSize(80);
    gameOverText.setPosition(viewport.x / 2 - gameOverText.getLocalBounds().width / 2, viewport.y / 3);

    namePromptText.setFont(font);
    namePromptText.setString("Enter your name:");
    namePromptText.setCharacterSize(24);
    namePromptText.setFillColor(sf::Color::Black);
    namePromptText.setPosition(viewport.x / 2 - namePromptText.getLocalBounds().width / 2, viewport.y / 2);

    playerNameText.setFont(font);
    playerNameText.setCharacterSize(24);
    playerNameText.setFillColor(sf::Color::Black);
    playerNameText.setPosition(viewport.x / 2, viewport.y / 2 + 30);

    quitButton = std::make_unique<MenuUI>(font, sf::FloatRect(498,520,300,64), "Submit");

    this->durationText.setFont(this->font);
    this->durationText.setCharacterSize(40);
    this->durationText.setFillColor(sf::Color::Black);
    this->durationText.setPosition(viewport.x / 2, viewport.y * 0.61f);
    this->minutes = elapsedMinutes;
    this->seconds = elapsedSeconds;
    this->durationText.setString("Time: " + std::to_string(this->minutes) + "m " + std::to_string(this->seconds) + "s");
    durationText.setOrigin(durationText.getLocalBounds().width/2,0);

}

GameOverState::~GameOverState() = default;

bool GameOverState::isValidPlayerName(const std::string& name) {
    std::regex pattern("^[a-zA-Z0-9]{1,16}$");
    return std::regex_match(name, pattern);
}

void GameOverState::savePlayerScore(const std::string& name) const
{
    std::ofstream outFile("HighsSores.txt", std::ios::app);
    if (outFile.is_open()) {
        outFile << name << " " << score << " " << minutes << " " << seconds << "\n";
        outFile.close();
    }
}

void GameOverState::updateKeybinds(const float&) {
    this->checkForQuit();
}

void GameOverState::handleInput(sf::Event& event) {
    if (event.type == sf::Event::TextEntered) {
        if (event.text.unicode == '\b' && !playerName.empty()) {
            playerName.pop_back();
        }
        else if (event.text.unicode != '\b') {
            std::string tempName = playerName + static_cast<char>(event.text.unicode);
            if (isValidPlayerName(tempName)) {
                this->playerName += static_cast<char>(event.text.unicode);
            }
            else {
                this->soundManager->getSound("Cancel").play();
            }
        }
    }
}

void GameOverState::update(const float&) {
    this->updateMousePos();
    quitButton->update(this->mousePos);

    if (quitButton->isPressed()) {
        this->savePlayerScore(playerName);
        soundManager->getMusic("GameoverTheme").stop();
        soundManager->getMusic("MainTheme").play();
        next = {Screen::Menu};

    }
    this->playerNameText.setString(playerName);
    playerNameText.setOrigin(playerNameText.getLocalBounds().width/2,0);
}

void GameOverState::render(sf::RenderTarget* target) {
    if (!target) {
        target = this->window;
    }
    target->draw(this->background);
    target->draw(gameOverText);
    target->draw(crystalsText);
    target->draw(namePromptText);
    target->draw(playerNameText);
    quitButton->render(target);
    target->draw(this->durationText);

}
