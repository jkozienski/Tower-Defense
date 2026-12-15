#include <stdexcept>
#include "ui/GameplayUI.h"

namespace {
constexpr std::array prices{50, 125, 225};
constexpr std::array textures{"TurretLVL1", "TurretLVL2", "TurretLVL3"};
}

GameplayUI::GameplayUI(sf::RenderWindow* window, TextureManager* textureManager, SoundManager* soundManager,WaveManager* waveManager, Player* player, Map* map)
    : font(textureManager->getFont()), window(window), waveManager(waveManager), player(player), map(map),
      textureManager(textureManager), soundManager(soundManager) {
    initTexts();
    initHealthSprites();
    initCoinSprite();
    initWaveSprite();
    initTurretSprites();
}

void GameplayUI::updateMousePos()
{
    this->TEMPmousePos = sf::Mouse::getPosition(*this->window);
    this->mousePos.x = TEMPmousePos.x;
    this->mousePos.y = TEMPmousePos.y;
}

void GameplayUI::updateMouseState()
{
    mouseLeftPressedLastFrame = mouseLeftPressed;
    mouseLeftPressed = sf::Mouse::isButtonPressed(sf::Mouse::Left);

    mouseRightPressedLastFrame = mouseRightPressed;
    mouseRightPressed = sf::Mouse::isButtonPressed(sf::Mouse::Right);
}

bool GameplayUI::RightMouseClick()
{
    return mouseRightPressedLastFrame && !mouseRightPressed;
}

void GameplayUI::updateCoinAmount() {
    if (displayedCoins != player->getCoins()) {
        displayedCoins = player->getCoins();
        coinAmount.setString(std::to_string(displayedCoins));
    }
    if (selection || !turretSelected()) return;
    for (std::size_t i = 0; i < menuTowers.size(); ++i) {
        if (menuTowers[i].getGlobalBounds().contains(mousePos) && player->getCoins() >= prices[i]) {
            selection = i;
            player->decreaseCoins(prices[i]);
            return;
        }
    }
}

void GameplayUI::cancelPurchase() {
    if (!selection) return;
    soundManager->getSound("Cancel").play();
    player->increaseCoins(prices[*selection]);
    selection.reset();
    preview = {};
}

void GameplayUI::updateHealth()
{
    int health = this->player->getHealth();
    if (health == displayedHealth) return;
    displayedHealth = health;
    for (int i = 0; i < 5; ++i) {
        if (health >= 2) {
            this->healthSprites[i].setTexture(this->textureManager->getTexture("HPfull"));
            health -= 2;

        }
        else if (health == 1) {
            this->healthSprites[i].setTexture(this->textureManager->getTexture("HPhalf"));

            health -= 1;
        }
        else {

            this->healthSprites[i].setTexture(this->textureManager->getTexture("HPnull"));
        }
    }

}

std::unique_ptr<Tower> GameplayUI::createTower(std::size_t index) const {
    constexpr float speed = 550.f;
    switch (index) {
    case 0: return std::make_unique<TowerLow>(speed, textureManager, soundManager, waveManager, player, 3, 120, prices[0]);
    case 1: return std::make_unique<TowerMid>(speed, textureManager, soundManager, waveManager, player, 4, 135, prices[1]);
    case 2: return std::make_unique<TowerHigh>(speed, textureManager, soundManager, waveManager, player, 6, 180, prices[2]);
    default: throw std::out_of_range("Unknown tower index");
    }
}

void GameplayUI::buyTower(std::vector<std::unique_ptr<Tower>>& towers) {
    if (!selection || !turretSelected()) return;
    const auto width = map->getWidthTile();
    const auto height = map->getHeightTile();
    const int x = static_cast<int>(mousePos.x / width);
    const int y = static_cast<int>(mousePos.y / height);
    const sf::FloatRect cell(x * width, y * height, width, height);
    for (const auto& tower : towers) {
        if (tower->sprite.getGlobalBounds().intersects(cell)) return;
    }

    preview.setTexture(textureManager->getTexture(textures[*selection]), true);
    if (!map->canPlaceTower(x, y)) return;

    auto tower = createTower(*selection);
    tower->setPosition(cell.left, cell.top);
    towers.push_back(std::move(tower));
    selection.reset();
    preview = {};
    soundManager->getSound("TowerBuy").play();
}

bool GameplayUI::turretSelected() const
{
    return mouseLeftPressedLastFrame && !mouseLeftPressed;
}


void GameplayUI::initTexts() {
    this->playerHealthText.setString("HP:");
    this->playerHealthText.setFont(this->font);
    this->playerHealthText.setCharacterSize(40);
    this->playerHealthText.setFillColor(sf::Color::Black);
    this->playerHealthText.setPosition(this->window->getSize().x * 0.018f, this->window->getSize().y * 0.742f);

    this->turretBuyMenuText.setString("Buy:");
    this->turretBuyMenuText.setFont(this->font);
    this->turretBuyMenuText.setCharacterSize(40);
    this->turretBuyMenuText.setFillColor(sf::Color::Black);
    this->turretBuyMenuText.setPosition(this->window->getSize().x * 0.25f, this->window->getSize().y * 0.742f);

    this->playerCoinsText.setString("Coins:");
    this->playerCoinsText.setFont(this->font);
    this->playerCoinsText.setCharacterSize(40);
    this->playerCoinsText.setFillColor(sf::Color::Black);
    this->playerCoinsText.setPosition(this->window->getSize().x * 0.5f, this->window->getSize().y * 0.742f);

    this->coinAmount.setString(std::to_string(this->player->getCoins()));
    this->coinAmount.setFont(this->font);
    this->coinAmount.setCharacterSize(40);
    this->coinAmount.setFillColor(sf::Color::Yellow);
    this->coinAmount.setPosition(this->window->getSize().x * 0.55f, this->window->getSize().y * 0.835f);

    for (std::size_t i = 0; i < prices.size(); ++i) {
        auto& label = turretCostText.emplace_back(std::to_string(prices[i]), font, 20);
        label.setFillColor(sf::Color::Yellow);
        label.setPosition(window->getSize().x * 0.269f + i * 1.8f * map->getHeightTile(),
                          window->getSize().y * 0.9303f);
    }

    this->waveNumberText.setString("Wave: ");
    this->waveNumberText.setFont(this->font);
    this->waveNumberText.setCharacterSize(40);
    this->waveNumberText.setFillColor(sf::Color::Black);
    this->waveNumberText.setPosition(this->window->getSize().x * 0.728f, this->window->getSize().y * 0.742f);

    this->waveNumber.setString(std::to_string(this->waveManager->getWaveNumber()));
    this->waveNumber.setFont(this->font);
    this->waveNumber.setCharacterSize(40);
    this->waveNumber.setFillColor(sf::Color::Black);
    this->waveNumber.setPosition(this->window->getSize().x * 0.84f, this->window->getSize().y * 0.809f);

    this->playerScore.setString(std::to_string(this->player->getScore()));
    this->playerScore.setFont(this->font);
    this->playerScore.setCharacterSize(40);
    this->playerScore.setFillColor(sf::Color::Black);
    this->playerScore.setPosition(this->window->getSize().x * 0.775f, this->window->getSize().y * 0.08f);

    this->scoreText.setString("Score:");
    this->scoreText.setFont(this->font);
    this->scoreText.setCharacterSize(40);
    this->scoreText.setFillColor(sf::Color::Black);
    this->scoreText.setPosition(this->window->getSize().x * 0.63f, this->window->getSize().y * 0.08f);

    this->startGameText.setString("Start");
    this->startGameText.setFont(this->font);
    this->startGameText.setCharacterSize(40);
    this->startGameText.setFillColor(sf::Color::Black);
    this->startGameText.setPosition(this->window->getSize().x * 0.728f, this->window->getSize().y * 0.742f);
}

void GameplayUI::initHealthSprites() {

    for (int i = 0; i < 5; ++i) {
        sf::Sprite sprite(this->textureManager->getTexture("HPfull"));
        sprite.setPosition(this->window->getSize().x * 0.018f + i * 50, this->window->getSize().y * 0.81f);
        this->healthSprites.push_back(sprite);
    }
}

void GameplayUI::initTurretSprites()
{
    float scale = 1.8f;

    for (std::size_t i = 0; i < menuTowers.size(); ++i) {
        menuTowers[i].setTexture(textureManager->getTexture(textures[i]));
        menuTowers[i].setScale(scale, scale);
        menuTowers[i].setPosition(window->getSize().x * 0.25f + i * scale * map->getHeightTile(),
                                  window->getSize().y * 0.683f + map->getHeightTile() * scale);
    }
}

void GameplayUI::initCoinSprite()
{
   sf::Sprite coin(this->textureManager->getTexture("Coin"));
   float spaceBtwn = 1.8f;
    coin.setScale(1.4f, 1.4f);
    for (size_t i = 0; i < 3; i++)
    {
        coin.setPosition(this->window->getSize().x * 0.25f + i * spaceBtwn * this->map->getHeightTile(), (this->window->getSize().y * 0.865f) + this->map->getHeightTile());
        this->coinSprite.push_back(coin);
    }
    coin.setScale(3.5f, 3.5f);
    coin.setPosition(this->window->getSize().x * 0.5f, this->window->getSize().y * 0.83f);
    this->coinSprite.push_back(coin);

}

void GameplayUI::initWaveSprite()
{
    this->waveIconSprite.setTexture(this->textureManager->getTexture("WaveIcon"));
    this->waveIconSprite.setScale(sf::Vector2f(2.3f,2.3f));
    this->waveIconSprite.setPosition(this->window->getSize().x * 0.745f, this->window->getSize().y * 0.8f);
}

void GameplayUI::checkWaveButton() {
    if (this->waveIconSprite.getGlobalBounds().contains(mousePos)) {
        if (!isHoveringIcon) {
            this->waveIconSprite.setScale(2.5f, 2.5f);
            isHoveringIcon = true;
        }

        if (mouseLeftPressed) {
            if (!this->waveManager->getWaveExists()) {
                this->waveManager->startNewWave();
                this->soundManager->getSound("NextWave").play();
            }
        }
    }
    else {
        if (isHoveringIcon) {
            this->waveIconSprite.setScale(2.3f, 2.3f);
            isHoveringIcon = false;
        }
    }
}

void GameplayUI::pollInput() {
    this->updateMousePos();
    this->updateMouseState();
    this->checkWaveButton();

}

void GameplayUI::update(std::vector<std::unique_ptr<Tower>>& towers) {
    this->updateCoinAmount();
    this->updateHealth();
    buyTower(towers);
    if (displayedWave != waveManager->getWaveNumber()) {
        displayedWave = waveManager->getWaveNumber();
        waveNumber.setString(std::to_string(displayedWave));
    }
    if (displayedScore != player->getScore()) {
        displayedScore = player->getScore();
        playerScore.setString(std::to_string(displayedScore));
    }

    if (RightMouseClick()) cancelPurchase();
}

void GameplayUI::render(sf::RenderTarget* target) {
    target->draw(this->playerCoinsText);
    target->draw(this->playerHealthText);
    target->draw(this->turretBuyMenuText);
    target->draw(this->coinAmount);
    if (this->waveManager->getWaveExists() == false) {
        this->startGameText.setFillColor(sf::Color::Yellow);
        target->draw(this->startGameText);
    }
    else {
        target->draw(this->waveNumberText);

    }
    target->draw(this->waveNumber);

    for (auto& turretCost : this->turretCostText)
    {
        target->draw(turretCost);
    }

    for (auto& health : this->healthSprites) {
        target->draw(health);
    }
    for (auto& coin : this->coinSprite) {
        target->draw(coin);
    }

    for (const auto& icon : menuTowers) target->draw(icon);
}

void GameplayUI::renderOverlay(sf::RenderTarget* target) {
    target->draw(this->waveIconSprite);

    if (preview.getTexture()) {
        const auto bounds = preview.getGlobalBounds();
        preview.setPosition(mousePos.x - bounds.width / 2, mousePos.y - bounds.height / 2);
        target->draw(preview);
    }
    target->draw(this->playerScore);
    target->draw(this->scoreText);
}
