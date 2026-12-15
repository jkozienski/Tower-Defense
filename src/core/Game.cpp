#include "core/Game.h"

void Game::initWindow() {
    this->window = new sf::RenderWindow(sf::VideoMode(1296, 720), "Tower Defense - JKozienski", sf::Style::None);
    if (!icon.loadFromFile("assets/textures/ui/GameIcon.png")) {
        std::cerr << "Nie wczytano Ikony Gry\n";
    }
    this->window->setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

}

void Game::initStates() {
    this->states.push(new MainMenu(this->window, &this->states, this->textureManager,this->soundManager));
}

void Game::initTextures()
{
    this->textureManager->loadTexture("GameStateBG", "assets/textures/backgrounds/BGGameState2.png");
    this->textureManager->loadTexture("MainMenuBG", "assets/textures/backgrounds/Menu.png");
    this->textureManager->loadTexture("HighScoresBG", "assets/textures/backgrounds/HighScoresBG.png");
    this->textureManager->loadTexture("GameOver", "assets/textures/backgrounds/GameOver.png");
    this->textureManager->loadTexture("PathTile", "assets/textures/ui/PathTile.png");

    this->textureManager->loadTexture("TankEasy", "assets/textures/enemies/Tank1.png");
    this->textureManager->loadTexture("TankMedium", "assets/textures/enemies/Tank2.png");
    this->textureManager->loadTexture("TankHard", "assets/textures/enemies/Tank3.png");

    this->textureManager->loadTexture("HPfull", "assets/textures/ui/HPfull.png");
    this->textureManager->loadTexture("HPhalf", "assets/textures/ui/HPhalf.png");
    this->textureManager->loadTexture("HPnull", "assets/textures/ui/HPnull.png");

    this->textureManager->loadTexture("TurretLVL1", "assets/textures/towers/Turret1.png");
    this->textureManager->loadTexture("TurretLVL2", "assets/textures/towers/Turret2.png");
    this->textureManager->loadTexture("TurretLVL3", "assets/textures/towers/Turret3.png");
    this->textureManager->loadTexture("Projectile1", "assets/textures/towers/Projectile1.png");

    this->textureManager->loadTexture("Coin", "assets/textures/ui/coin.png");
    this->textureManager->loadTexture("PathTile", "assets/textures/ui/PathTile.png");
    this->textureManager->loadTexture("WaveIcon", "assets/textures/ui/WaveIcon.png");

}

void Game::initSounds()
{
    this->soundManager->loadSound("TankExplosion", "assets/sounds/large-explosion-2.wav");
    this->soundManager->loadSound("MainTheme", "assets/music/Battle of the Bytes.mp3");
    this->soundManager->loadSound("GameplayTheme", "assets/music/Battle Hymn of the Bitcrushers.mp3");
    this->soundManager->loadSound("GameoverTheme", "assets/music/Game Over.mp3");

    this->soundManager->loadSound("TowerBuy", "assets/sounds/money-bag.wav");
    this->soundManager->loadSound("ButtonClick", "assets/sounds/8-bit-damage.wav");
    this->soundManager->loadSound("Cancel", "assets/sounds/retro-video-game-sfx-ouch.wav");
    this->soundManager->loadSound("NextWave", "assets/sounds/buttonpress.wav");
}
Game::Game() {
    this->initSounds();
    this->initWindow();

    this->soundManager->getSound("MainTheme").play();
    this->soundManager->getSound("MainTheme").setLoop(1);

    this->initStates();
    this->initTextures();
}

Game::~Game() {
    delete this->window;
    delete this->textureManager;
    delete this->soundManager;
    delete this->button;

    while (!this->states.empty()) {
        delete this->states.top();
        this->states.pop();
    }
}

void Game::updateDt() {
    this->dt = this->dtClock.restart().asSeconds();
}

void Game::updateSFMLEvents() {
    while (this->window->pollEvent(this->sfEvent)) {
        if (this->sfEvent.type == sf::Event::Closed) {
            this->window->close();
        }

        if (!this->states.empty()) {
            this->states.top()->handleInput(this->sfEvent);
        };

    }
}

void Game::update() {
    this->updateSFMLEvents();

    if (!this->states.empty()) {
        this->states.top()->update(this->dt);

        if (this->states.top()->getQuit()) {
            this->states.top()->endState();
            delete this->states.top();
            this->states.pop();
            if (this->states.empty()) {
                this->states.push(new MainMenu(this->window, &this->states, this->textureManager, this->soundManager));

            }
            else if (this->states.top()->getMenuReturn()) {
                this->states.push(new MainMenu(this->window, &this->states, this->textureManager, this->soundManager));

            }
        }
    }
    else {
        this->window->close();
    }
}
void Game::render() {
    this->window->clear(sf::Color::Black);

    if (!this->states.empty()) {
        this->states.top()->render(this->window);
    }

    this->window->display();
}

void Game::run() {
    while (this->window->isOpen()) {
        this->updateDt();
        this->update();
        this->render();
    }
}
