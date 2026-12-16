#include <fstream>
#include "ui/MenuFrame.h"
#include "states/GameOverState.h"

GameOverState::GameOverState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio, int finalScore, int elapsedMinutes, int elapsedSeconds, std::uint64_t crystals, int reachedWave)
    : State(renderWindow, texturesIn, audio), score(finalScore), wave(reachedWave),
      earnedCP(crystals), minutes(elapsedMinutes), seconds(elapsedSeconds) {
    quitButton = std::make_unique<MenuUI>(font, sf::FloatRect(498,520,300,64), "Skip",18);
}

GameOverState::~GameOverState() = default;

bool GameOverState::isValidPlayerName(const std::string& name) {
    static const std::regex pattern("^[a-zA-Z0-9]{1,16}$");
    return std::regex_match(name, pattern);
}

void GameOverState::savePlayerScore(const std::string& name) const
{
    if (!isValidPlayerName(name)) return;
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
        const bool wasEmpty=playerName.empty();
        if (event.text.unicode == '\b' && !playerName.empty()) {
            playerName.pop_back();
        }
        else if (event.text.unicode != '\b' && event.text.unicode < 128) {
            std::string tempName = playerName + static_cast<char>(event.text.unicode);
            if (isValidPlayerName(tempName)) {
                this->playerName += static_cast<char>(event.text.unicode);
            }
            else {
                this->soundManager->getSound("Cancel").play();
            }
        }
        if (wasEmpty!=playerName.empty()) quitButton->setLabel(playerName.empty() ? "Skip" : "Submit");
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
}

void GameOverState::render(sf::RenderTarget* target) {
    auto& out=target ? *target : *window;
    ui::Canvas c(out,textureManager->getUIAtlas(),font);
    ui::menuFrame(out,c,"Game Over","skull");
    const auto stat = [&](float x,const char* icon,const char* label,const std::string& value,
                          sf::Color color=ui::theme::paper) {
        c.panel({x,146,238,152},11);
        c.icon({Sheet::General,icon},{x+96,159,46,46});
        c.text({x+10,207,218,30},label,15,ui::theme::gold);
        c.text({x+10,240,218,42},value,24,color);
    };
    stat(148,"flag","Wave",std::to_string(wave));
    stat(402,"trophy","Score",std::to_string(score));
    stat(656,"clock","Time",std::to_string(minutes)+(seconds<10 ? ":0" : ":")+std::to_string(seconds));
    stat(910,"crystal","Earned","+"+std::to_string(earnedCP)+" CP",{119,236,255});
    c.divider({213,318,870,12});
    c.text({348,349,600,42},"Enter your name",21,ui::theme::gold);
    c.panel({368,401,560,66},11);
    c.text({385,409,526,50},playerName.empty() ? "_" : playerName,22);
    c.text({348,472,600,34},"1-16 letters or digits",15,ui::theme::muted);
    quitButton->renderButton(c,ui::Tone::Green);
}
