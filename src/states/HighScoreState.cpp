#include <fstream>
#include <algorithm>
#include <sstream>
#include "states/HighScoreState.h"

HighScoresState::HighScoresState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio) : State(renderWindow, texturesIn, audio) {
    prepareBackground("HighScoresBG");
    returnButton = std::make_unique<MenuUI>(font, sf::FloatRect(965,596,300,64), "Return");
    this->loadAndSortScores();

    this->initMainText();
    prepareRows();
}

HighScoresState::~HighScoresState() = default;

void HighScoresState::loadAndSortScores()
{
    if (!std::filesystem::exists("HighsSores.txt")) {
        std::ofstream outFile("HighsSores.txt");
    }
    std::ifstream inFile("HighsSores.txt");
    std::string line;
    while (std::getline(inFile, line)) {
        std::istringstream iss(line);
        std::string name;
        int score;
        int minutes;
        int seconds;
        if (iss >> name >> score >> minutes >> seconds) {
            highScores.emplace_back(name, score, minutes, seconds);
        }
    }

    std::sort(highScores.begin(), highScores.end(), [](const std::tuple<std::string, int, int, int>& a, const std::tuple<std::string, int, int, int>& b) {
        return std::get<1>(b) < std::get<1>(a);
        });
}


void HighScoresState::initMainText()
{
    this->mainText.setString("Leaderboard");
    this->mainText.setFont(this->font);
    this->mainText.setCharacterSize(60);
    this->mainText.setFillColor(sf::Color::Black);

    const sf::Vector2f windowSize(window->getView().getSize());
    this->mainText.setPosition((windowSize.x-mainText.getLocalBounds().width)/2, windowSize.y*0.08f);
}

void HighScoresState::updateKeybinds(const float&) {
    this->checkForQuit();
}


void HighScoresState::update(const float&) {
    this->updateMousePos();
    this->returnButton->update(this->mousePos);

    if (this->returnButton->isPressed()) {
        this->soundManager->getSound("ButtonClick").play();
        next = {Screen::Menu};

    }
}

void HighScoresState::render(sf::RenderTarget* target) {
    if (!target) {
        target = this->window;
    }

    target->draw(background);

    returnButton->render(target);
    target->draw(this->mainText);

    for (const auto& row : rows) target->draw(row);
}

void HighScoresState::prepareRows() {
    const sf::Vector2f viewport(window->getView().getSize());
    rows.reserve(8);
    sf::Text scoreText;
    scoreText.setFont(this->font);
    int size = 36;
    scoreText.setCharacterSize(size);
    scoreText.setFillColor(sf::Color::Yellow);
    float yOffset = 200.0f;

    auto topScores = highScores | std::views::take(8);
    for (const auto& score : topScores) {
        std::string displayText = std::get<0>(score) + " - " + std::to_string(std::get<1>(score)) + ", " +
            std::to_string(std::get<2>(score)) + "m " + std::to_string(std::get<3>(score)) + "s ";

        scoreText.setString(displayText);
        scoreText.setCharacterSize(size);
        while (scoreText.getLocalBounds().width > viewport.x - 160 && scoreText.getCharacterSize() > 12)
            scoreText.setCharacterSize(scoreText.getCharacterSize()-1);
        scoreText.setPosition(viewport.x / 2 - scoreText.getLocalBounds().width / 2, yOffset);
        rows.push_back(scoreText);
        yOffset += 45.0f;
        if (size > 25) {
            size -= 4;
            scoreText.setFillColor(sf::Color::Black);
            scoreText.setCharacterSize(size);
        }
    }
}
