#include "core/Game.h"
#include "states/MainMenu.h"
#include "states/GameState.h"
#include "states/GameOverState.h"
#include "states/OptionsState.h"
#include "states/HighScoreState.h"

void Game::initWindow() {
    window.create(sf::VideoMode(1296, 720), "Tower Defense - JKozienski", sf::Style::None);
    if (!icon.loadFromFile("assets/textures/ui/GameIcon.png")) {
        std::cerr << "Nie wczytano Ikony Gry\n";
        return;
    }
    window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

}

void Game::applyTransition(Transition transition) {
    switch (transition.screen) {
    case Screen::Stay:
        return;
    case Screen::Menu:
        activeState = std::make_unique<MainMenu>(&window, &textureManager, &soundManager);
        break;
    case Screen::Gameplay:
        activeState = std::make_unique<GameState>(&window, &textureManager, &soundManager);
        break;
    case Screen::Options:
        activeState = std::make_unique<OptionsState>(&window, &textureManager, &soundManager);
        break;
    case Screen::HighScores:
        activeState = std::make_unique<HighScoresState>(&window, &textureManager, &soundManager);
        break;
    case Screen::GameOver:
        activeState = std::make_unique<GameOverState>(&window, &textureManager, &soundManager,
            transition.score, transition.minutes, transition.seconds);
        break;
    case Screen::Exit:
        window.close();
        return;
    }

    // Gameplay timing and volume controls are frame-sensitive.
    const bool staticScreen = transition.screen == Screen::Menu || transition.screen == Screen::HighScores;
    window.setFramerateLimit(staticScreen ? 60 : 0);
}

void Game::initTextures()
{
    textureManager.loadTexture("GameStateBG", "assets/textures/backgrounds/BGGameState2.png");
    textureManager.loadTexture("MainMenuBG", "assets/textures/backgrounds/Menu.png");
    textureManager.loadTexture("HighScoresBG", "assets/textures/backgrounds/HighScoresBG.png");
    textureManager.loadTexture("GameOver", "assets/textures/backgrounds/GameOver.png");
    textureManager.loadTexture("PathTile", "assets/textures/ui/PathTile.png");

    textureManager.loadTexture("TankEasy", "assets/textures/enemies/Tank1.png");
    textureManager.loadTexture("TankMedium", "assets/textures/enemies/Tank2.png");
    textureManager.loadTexture("TankHard", "assets/textures/enemies/Tank3.png");

    textureManager.loadTexture("HPfull", "assets/textures/ui/HPfull.png");
    textureManager.loadTexture("HPhalf", "assets/textures/ui/HPhalf.png");
    textureManager.loadTexture("HPnull", "assets/textures/ui/HPnull.png");

    textureManager.loadTexture("TurretLVL1", "assets/textures/towers/Turret1.png");
    textureManager.loadTexture("TurretLVL2", "assets/textures/towers/Turret2.png");
    textureManager.loadTexture("TurretLVL3", "assets/textures/towers/Turret3.png");
    textureManager.loadTexture("Projectile1", "assets/textures/towers/Projectile1.png");

    textureManager.loadTexture("Coin", "assets/textures/ui/coin.png");
    textureManager.loadTexture("WaveIcon", "assets/textures/ui/WaveIcon.png");

}

void Game::initSounds()
{
    soundManager.loadSound("TankExplosion", "assets/sounds/large-explosion-2.wav");
    soundManager.loadMusic("MainTheme", "assets/music/Battle of the Bytes.mp3");
    soundManager.loadMusic("GameplayTheme", "assets/music/Battle Hymn of the Bitcrushers.mp3");
    soundManager.loadMusic("GameoverTheme", "assets/music/Game Over.mp3");

    soundManager.loadSound("TowerBuy", "assets/sounds/money-bag.wav");
    soundManager.loadSound("ButtonClick", "assets/sounds/8-bit-damage.wav");
    soundManager.loadSound("Cancel", "assets/sounds/retro-video-game-sfx-ouch.wav");
    soundManager.loadSound("NextWave", "assets/sounds/buttonpress.wav");
}
Game::Game() {
    this->initSounds();
    this->initWindow();

    soundManager.getMusic("MainTheme").play();
    soundManager.getMusic("MainTheme").setLoop(1);

    this->initTextures();
    applyTransition({Screen::Menu});
}

void Game::updateDt() {
    this->dt = this->dtClock.restart().asSeconds();
}

void Game::updateSFMLEvents() {
    while (window.pollEvent(this->sfEvent)) {
        if (this->sfEvent.type == sf::Event::Closed) {
            window.close();
            return;
        }

        activeState->handleInput(sfEvent);
    }
}

void Game::update() {
    updateSFMLEvents();
    if (!window.isOpen()) return;

    activeState->update(dt);
    // Replace the state only after its update has returned.
    applyTransition(activeState->transition());
}

void Game::render() {
    window.clear(sf::Color::Black);
    activeState->render(&window);
    window.display();
}

void Game::run() {
    while (window.isOpen()) {
        this->updateDt();
        this->update();
        if (window.isOpen()) this->render();
    }
}
