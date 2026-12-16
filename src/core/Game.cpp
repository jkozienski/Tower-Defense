#include "core/Game.h"
#include "states/MainMenu.h"
#include "states/PowerUpsState.h"
#include "states/GameState.h"
#include "states/GameOverState.h"
#include "states/OptionsState.h"
#include "states/HighScoreState.h"

void Game::applyTransition(Transition transition) {
    switch (transition.screen) {
    case Screen::Stay:
        return;
    case Screen::Menu:
        activeState = std::make_unique<MainMenu>(&window, &textureManager, &soundManager);
        break;
    case Screen::Gameplay:
        activeState = std::make_unique<GameState>(&window, &textureManager, &soundManager, progression);
        break;
    case Screen::PowerUps:
        activeState = std::make_unique<PowerUpsState>(&window,&textureManager,&soundManager,progression);
        break;
    case Screen::Options:
        activeState = std::make_unique<OptionsState>(&window, &textureManager, &soundManager,display);
        break;
    case Screen::HighScores:
        activeState = std::make_unique<HighScoresState>(&window, &textureManager, &soundManager);
        break;
    case Screen::GameOver:
        activeState = std::make_unique<GameOverState>(&window, &textureManager, &soundManager,
            transition.score, transition.minutes, transition.seconds, transition.crystals);
        break;
    case Screen::Exit:
        window.close();
        return;
    }

}

void Game::initTextures()
{
    textureManager.loadTexture("GameStateBG", "assets/textures/backgrounds/BGGameState2.png");
    textureManager.loadTexture("MainMenuBG", "assets/textures/backgrounds/Menu.png");
    textureManager.loadTexture("HighScoresBG", "assets/textures/backgrounds/HighScoresBG.png");
    textureManager.loadTexture("GameOver", "assets/textures/backgrounds/GameOver.png");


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
Game::Game(std::filesystem::path file) : display(window,file),
    progression(file.empty() ? std::filesystem::path{} : file.parent_path()/"progression.dat") {
    this->initSounds();
    display.open();

    soundManager.getMusic("MainTheme").play();
    soundManager.getMusic("MainTheme").setLoop(1);

    this->initTextures();
    applyTransition({Screen::Menu});
}

void Game::updateDt() {
    this->dt = this->dtClock.restart().asSeconds();
}

void Game::dispatchEvent(sf::Event& event, bool focused) {
    if (event.type == sf::Event::LostFocus || event.type == sf::Event::GainedFocus || !focused) {
        waitForRelease = true;
#ifdef TD_UI_PLAYGROUND
        f8Held=false;
        if (playground) playground->cancel();
#endif
        return;
    }
#ifdef TD_UI_PLAYGROUND
    if (event.type==sf::Event::KeyReleased && event.key.code==sf::Keyboard::F8) f8Held=false;
    if (event.type==sf::Event::KeyPressed && event.key.code==sf::Keyboard::F8) {
        if (f8Held || display.confirming()) return;
        f8Held=true;
        if (playground) {
            playground.reset();
            waitForRelease=true;
        } else {
            try {
                playground.emplace(textureManager.getUIAtlas(),textureManager.getFont());
            } catch (const std::exception& error) {
                std::cerr << "UI Playground: " << error.what() << '\n';
            }
        }
        return;
    }
    if (playground) {
        if (!playground->event(event,window)) {
            playground.reset();
            waitForRelease=true;
        }
        return;
    }
#endif
    if (!waitForRelease) activeState->handleInput(event);
}

void Game::updateSFMLEvents() {
    while (window.pollEvent(this->sfEvent)) {
        if (this->sfEvent.type == sf::Event::Closed) {
            window.close();
            return;
        }

        if (sfEvent.type == sf::Event::Resized) Display::fitView(window);
        dispatchEvent(sfEvent, window.hasFocus());
    }
}

void Game::update() {
    updateSFMLEvents();
    if (!window.isOpen()) return;
#ifdef TD_UI_PLAYGROUND
    if (playground) return;
#endif

    // SFML real-time polling reads global input, even when another app is active.
    const bool focused = window.hasFocus();
    if (!focused) waitForRelease = true;
    activeState->setInputEnabled(focused && !waitForRelease);
    if (focused && waitForRelease && !sf::Mouse::isButtonPressed(sf::Mouse::Left)
        && !sf::Mouse::isButtonPressed(sf::Mouse::Right)
        && !sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)
        && !sf::Keyboard::isKeyPressed(sf::Keyboard::F3)) {
        waitForRelease = false;
    }
    activeState->update(dt);
    // Replace the state only after its update has returned.
    const auto transition = activeState->transition();
    if (transition.screen != Screen::Stay) waitForRelease = true;
    applyTransition(transition);
}

void Game::render() {
    window.clear(sf::Color::Black);
#ifdef TD_UI_PLAYGROUND
    if (playground) {
        try {
            playground->render(window);
        } catch (const std::out_of_range& error) {
            std::cerr << "UI Playground: " << error.what() << '\n';
            playground.reset();
            waitForRelease = true;
            activeState->render(&window);
        }
    }
    else
#endif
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
