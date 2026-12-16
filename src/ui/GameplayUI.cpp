#include <stdexcept>
#include <algorithm>
#include <cmath>
#include "ui/GameplayUI.h"

GameplayUI::GameplayUI(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio,WaveManager* waves, Player* owner, Map* levelMap)
    : font(texturesIn->getFont()), window(renderWindow), waveManager(waves), player(owner), map(levelMap),
      textureManager(texturesIn), soundManager(audio) {
    initTexts();
    updateCoinAmount();
    countdown.setFont(font);
    countdown.setCharacterSize(19);
    countdown.setOutlineThickness(2.f);
    countdown.setOutlineColor(sf::Color::Black);
    const auto score = scoreText.getGlobalBounds();
    const float y = std::round(score.top + score.height/2);
    const float x = static_cast<float>(window->getView().getSize().x)/2;
    countdown.setPosition(x, y-9);
    timeTrack.setPosition(x-timeTrack.getSize().x/2, y+5);
    timeTrack.setFillColor({39, 27, 24});
    timeFill.setPosition(timeTrack.getPosition()+sf::Vector2f(3,3));

    // Batch the pixel-art icon once, using the same baseline as the score.
    constexpr const char* pixels[] = {
        "###########",
        "#ooooooooo#",
        "###########",
        ".#wwwwwww#.",
        ".#wgggggw#.",
        "..#ggggg#..",
        "...#ggg#...",
        "....#g#....",
        "...#wgw#...",
        "..#wwgww#..",
        ".#wwgggww#.",
        ".#ggggggg#.",
        "###########",
        "#ooooooooo#",
        "###########"
    };
    for (int row = 0; row < 15; ++row) {
        for (int col = 0; col < 11; ++col) {
            const char pixel = pixels[row][col];
            if (pixel == '.') continue;
            const sf::Color color = pixel == '#' ? sf::Color(35,21,17) :
                pixel == 'o' ? sf::Color(199,109,48) :
                pixel == 'g' ? sf::Color(255,201,32) : sf::Color(224,251,255);
            const sf::Vector2f p(timeTrack.getPosition().x-48+3.f*static_cast<float>(col), y-23+3.f*static_cast<float>(row));
            for (auto offset : {sf::Vector2f(0,0), sf::Vector2f(3,0), sf::Vector2f(3,3), sf::Vector2f(0,3)})
                hourglass.append(sf::Vertex(p+offset,color));
        }
    }
    updateHealth();
    initCoinSprite();
    initWaveSprite();
    initTurretSprites();
    initTrapIcons();
}

void GameplayUI::updateMousePos()
{
    this->TEMPmousePos = sf::Mouse::getPosition(*this->window);
    mousePos = window->mapPixelToCoords(TEMPmousePos);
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
    for (std::size_t i = 0; i < prices.size(); ++i) {
        const int price = player->price(upgrades::prices[i]);
        if (price != prices[i]) {
            prices[i] = price;
            turretCostText[i].setString(std::to_string(price));
        }
    }
    if (displayedCoins != player->getCoins()) {
        displayedCoins = player->getCoins();
        coinAmount.setString(std::to_string(displayedCoins));
    }
}

void GameplayUI::clearSelection() {
    selection.reset();
    paid = 0;
    preview = {};
    previewVisible = false;
    targetCell.reset();
    freeCells.clear();
    buildSites.clear();
}

void GameplayUI::cancelPurchase() {
    if (!selection) return;
    soundManager->getSound("Cancel").play();
    player->increaseCoins(paid);
    clearSelection();
}

void GameplayUI::pausePurchase() {
    player->increaseCoins(paid);
    clearSelection();
    pollInput(false);
}

void GameplayUI::updateHealth() {
    const int count = (player->getMaxHP()+1)/2;
    if (displayedHealth == player->getHealth() && static_cast<int>(healthSprites.size()) == count) return;
    displayedHealth = player->getHealth();
    healthSprites.resize(static_cast<std::size_t>(count));
    // Fit a grid inside the HP panel, preserving square pixels and gaps.
    int columns = 1, step = 0;
    for (int n = 1; n <= count; ++n) {
        const int cell = std::min({50,280/n,112/((count+n-1)/n)});
        if (cell > step) { columns = n; step = cell; }
    }
    for (int i = 0; i < count; ++i) {
        auto& heart = healthSprites[i];
        const int remaining = displayedHealth - 2*i;
        const auto* key = remaining >= 2 ? "HPfull" : remaining == 1 ? "HPhalf" : "HPnull";
        auto& texture = textureManager->getTexture(key);
        heart.setTexture(texture,true);
        const float scale = static_cast<float>(step-2)/static_cast<float>(texture.getSize().x);
        heart.setScale(scale,scale);
        heart.setPosition(23.f+static_cast<float>(i%columns*step),584.f+static_cast<float>(i/columns*step));
    }
}

std::unique_ptr<Tower> GameplayUI::createTower(std::size_t index) const {
    constexpr float speed = balance::projectileSpeed;
    const auto& spec = balance::towers.at(index);
    switch (index) {
    case 0: return std::make_unique<TowerLow>(speed, textureManager, soundManager, waveManager, player, spec.damage, spec.radius, prices[0]);
    case 1: return std::make_unique<TowerMid>(speed, textureManager, soundManager, waveManager, player, spec.damage, spec.radius, prices[1]);
    case 2: return std::make_unique<TowerHigh>(speed, textureManager, soundManager, waveManager, player, spec.damage, spec.radius, prices[2]);
    default: throw std::out_of_range("Unknown tower index");
    }
}

void GameplayUI::refreshSites(const std::vector<std::unique_ptr<Tower>>& towers) {
    freeCells.clear();
    buildSites.clear();
    const auto size = map->getSize();
    const float w = map->getWidthTile(), h = map->getHeightTile();
    auto add = [&](sf::FloatRect cell) {
        freeCells.push_back(cell);
        const float l = cell.left+2, r = cell.left+w-2, top = cell.top+2, bottom = cell.top+h-2;
        for (auto v : {sf::Vector2f(l,top),sf::Vector2f(r,top),sf::Vector2f(r,bottom),sf::Vector2f(l,bottom)})
            buildSites.append(sf::Vertex(v,trapTab ? sf::Color(12,169,121,125) : sf::Color(24,146,69,55)));
    };
    if (trapTab) {
        const auto& field = waveManager->traps;
        for (std::size_t i=1; i+1<map->waypoints().size(); ++i)
            if (field.available(i,static_cast<TrapKind>(*selection),waveManager->getEnemies()))
                add(field.cell(i));
        return;
    }
    for (int row = 0; row < size.y; ++row) {
        for (int col = 0; col < size.x; ++col) {
            const float x = static_cast<float>(col), y = static_cast<float>(row);
            if (!map->canPlaceTower(x,y)) continue;
            const sf::FloatRect cell(x*w,y*h,w,h);
            if (std::any_of(towers.begin(),towers.end(),[&](const auto& t){
                return t->footprint().intersects(cell);
            })) continue;
            add(cell);
        }
    }
}

bool GameplayUI::canBuy() const {
    return selection && targetCell && player->getCoins()+paid >= itemPrice(*selection);
}

void GameplayUI::updatePlacement(float dt) {
    const auto previous = targetCell;
    targetCell.reset();
    const auto hovered = std::find_if(freeCells.begin(),freeCells.end(),
        [&](const sf::FloatRect& cell) { return cell.contains(mousePos); });
    // Crossing a road, occupied cell or map edge always releases the lock.
    if (hovered != freeCells.end()) {
        const auto center = [](const sf::FloatRect& cell) {
            return sf::Vector2f(cell.left+cell.width/2,cell.top+cell.height/2);
        };
        const auto offset = mousePos-center(*hovered);
        if (offset.x*offset.x + offset.y*offset.y <= balance::snapRadius*balance::snapRadius)
            targetCell = *hovered;
        if (previous && (!trapTab || std::find(freeCells.begin(),freeCells.end(),*previous) != freeCells.end())) {
            const auto delta = mousePos-center(*previous);
            if (std::abs(delta.x) < previous->width/2 + balance::snapHysteresis &&
                std::abs(delta.y) < previous->height/2 + balance::snapHysteresis)
                targetCell = previous;
        }
    }

    auto goal = mousePos;
    if (targetCell) goal = {targetCell->left+targetCell->width/2,targetCell->top+targetCell->height/2};
    const auto gap = preview.getPosition()-goal;
    const float maxTravel = 1.5f * std::max(map->getWidthTile(),map->getHeightTile());
    // Start at the cursor on entry and after a large jump, without sweeping across the board.
    if (previewVisible && dt > 0 && gap.x*gap.x+gap.y*gap.y <= maxTravel*maxTravel)
        preview.setPosition(goal + gap*std::exp(-balance::previewResponse*dt));
    else preview.setPosition(goal);
    previewVisible = mousePos.y >= 0 && mousePos.y < 528 && mousePos.x >= 0 &&
                     mousePos.x < window->getView().getSize().x;
    previewRange.setPosition(preview.getPosition());
}

void GameplayUI::buyTower(std::vector<std::unique_ptr<Tower>>& towers, float dt) {
    if (turretSelected()) {
        if (sf::FloatRect(316,539,320,34).contains(mousePos)) {
            cancelPurchase();
            trapTab = mousePos.x >= 476;
            closeTrap();
            return;
        }
        for (std::size_t i=0; i<(trapTab ? trapIcons.size() : menuTowers.size()); ++i) {
            if (!itemBox(i).contains(mousePos)) continue;
            player->increaseCoins(paid);
            clearSelection();
            closeTrap();
            selection = i;
            const int price = itemPrice(i);
            paid = player->getCoins() >= price ? price : 0;
            player->decreaseCoins(paid);
            if (trapTab) {
                preview = trapIcons[i];
            } else {
                const auto& atlas = textureManager->getWorldAtlas().towers;
                preview = Tower::foundation(atlas,i);
                previewTop = Tower::mount(atlas,i);
            }
            const float radius = trapTab ? balance::traps[i].radius : static_cast<float>(balance::towers[i].radius)*player->globals().factor(upgrades::Range);
            previewRange.setRadius(radius);
            previewRange.setOrigin(radius,radius);
            previewRange.setPointCount(64);
            previewRange.setOutlineThickness(-2);
            highlight.setOutlineThickness(-3);
            if (!trapTab) refreshSites(towers);
            break;
        }
    }
    if (!selection) return;
    if (trapTab) refreshSites(towers);
    updatePlacement(dt);
    const bool valid = canBuy();
    const sf::Color tint = valid ? sf::Color(30,232,88) : sf::Color(255,52,55);
    preview.setColor((trapTab ? trapIcons[*selection].getColor() : sf::Color::White) *
                     (valid ? sf::Color(165,255,170,178) : sf::Color(255,135,135,175)));
    previewRange.setFillColor({tint.r,tint.g,tint.b,45});
    previewRange.setOutlineColor({tint.r,tint.g,tint.b,220});
    highlight.setFillColor({tint.r,tint.g,tint.b,105});
    highlight.setOutlineColor(tint);
    if (targetCell) {
        highlight.setSize({targetCell->width,targetCell->height});
        highlight.setPosition(targetCell->left,targetCell->top);
    }
    if (!turretSelected() || !valid) return;
    if (trapTab) {
        auto& field = waveManager->traps;
        const auto i = field.indexAt({targetCell->left+targetCell->width/2,targetCell->top+targetCell->height/2});
        if (!field.place(i,static_cast<TrapKind>(*selection),waveManager->getEnemies())) return;
    } else {
        auto tower = createTower(*selection);
        tower->setPosition(targetCell->left,targetCell->top);
        towers.push_back(std::move(tower));
    }
    player->decreaseCoins(itemPrice(*selection)-paid);
    clearSelection();
    soundManager->getSound("TowerBuy").play();
}

void GameplayUI::renderPlacement(sf::RenderTarget& target) const {
    if (!selection) return;
    target.draw(buildSites);
    if (!previewVisible) return;
    if (previewRange.getRadius() > 0) target.draw(previewRange);
    if (targetCell) target.draw(highlight);
    target.draw(preview);
    if (!trapTab) {
        auto top = previewTop;
        top.setColor(preview.getColor());
        top.setPosition(preview.getPosition()+sf::Vector2f(0,-10));
        target.draw(top);
    }
}

bool GameplayUI::turretSelected() const
{
    return mouseLeftPressedLastFrame && !mouseLeftPressed;
}


void GameplayUI::initTexts() {
    const sf::Vector2f viewport(window->getView().getSize());
    this->playerHealthText.setString("HP:");
    this->playerHealthText.setFont(this->font);
    this->playerHealthText.setCharacterSize(40);
    this->playerHealthText.setFillColor(sf::Color::Black);
    this->playerHealthText.setPosition(viewport.x * 0.018f, viewport.y * 0.742f);

    this->playerCoinsText.setString("Coins:");
    this->playerCoinsText.setFont(this->font);
    this->playerCoinsText.setCharacterSize(40);
    this->playerCoinsText.setFillColor(sf::Color::Black);
    this->playerCoinsText.setPosition(viewport.x * 0.5f, viewport.y * 0.742f);

    this->coinAmount.setString(std::to_string(this->player->getCoins()));
    this->coinAmount.setFont(this->font);
    this->coinAmount.setCharacterSize(40);
    this->coinAmount.setFillColor(sf::Color::Yellow);
    this->coinAmount.setPosition(viewport.x * 0.55f, viewport.y * 0.835f);

    for (std::size_t i = 0; i < prices.size(); ++i) {
        auto& label = turretCostText.emplace_back(std::to_string(prices[i]),font,16);
        label.setFillColor(sf::Color::Yellow);
        label.setPosition(itemBox(i).left+41,678);
    }

    this->waveNumberText.setString("Wave: ");
    this->waveNumberText.setFont(this->font);
    this->waveNumberText.setCharacterSize(40);
    this->waveNumberText.setFillColor(sf::Color::Black);
    this->waveNumberText.setPosition(viewport.x * 0.728f, viewport.y * 0.742f);

    this->waveNumber.setString(std::to_string(this->waveManager->getWaveNumber()));
    this->waveNumber.setFont(this->font);
    this->waveNumber.setCharacterSize(40);
    this->waveNumber.setFillColor(sf::Color::Black);
    this->waveNumber.setPosition(viewport.x * 0.84f, viewport.y * 0.809f);

    this->playerScore.setString(std::to_string(this->player->getScore()));
    this->playerScore.setFont(this->font);
    this->playerScore.setCharacterSize(40);
    this->playerScore.setFillColor(sf::Color::Black);
    this->playerScore.setPosition(viewport.x * 0.775f, viewport.y * 0.08f);

    this->scoreText.setString("Score:");
    this->scoreText.setFont(this->font);
    this->scoreText.setCharacterSize(40);
    this->scoreText.setFillColor(sf::Color::Black);
    this->scoreText.setPosition(viewport.x * 0.63f, viewport.y * 0.08f);

    this->startGameText.setString("Start");
    this->startGameText.setFont(this->font);
    this->startGameText.setCharacterSize(40);
    this->startGameText.setFillColor(sf::Color::Black);
    this->startGameText.setPosition(viewport.x * 0.728f, viewport.y * 0.742f);
}

void GameplayUI::initTurretSprites()
{
    for (std::size_t i=0; i<menuTowers.size(); ++i) {
        menuTowers[i] = textureManager->getWorldAtlas().towers.sprite(Tower::art[i].icon);
        menuTowers[i].setScale(.21f,.21f);
        menuTowers[i].setPosition(itemBox(i).left+52,644);
    }
}

void GameplayUI::initCoinSprite() {
    coinSprite.setTexture(textureManager->getTexture("Coin"));
    coinSprite.setScale(3.5f,3.5f);
    coinSprite.setPosition(648,598);
}

void GameplayUI::initWaveSprite()
{
    const sf::Vector2f viewport(window->getView().getSize());
    this->waveIconSprite.setTexture(this->textureManager->getTexture("WaveIcon"));
    this->waveIconSprite.setScale(sf::Vector2f(2.3f,2.3f));
    this->waveIconSprite.setPosition(viewport.x * 0.745f, viewport.y * 0.8f);
}

void GameplayUI::checkWaveButton() {
    if (this->waveIconSprite.getGlobalBounds().contains(mousePos)) {
        if (!isHoveringIcon) {
            this->waveIconSprite.setScale(2.5f, 2.5f);
            isHoveringIcon = true;
        }

        if (mouseLeftPressed && !mouseLeftPressedLastFrame) {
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

void GameplayUI::pollInput(bool enabled) {
    if (!enabled) {
        // Discard pending releases so returning cannot buy or cancel a tower.
        mouseLeftPressed = mouseLeftPressedLastFrame = false;
        mouseRightPressed = mouseRightPressedLastFrame = false;
        mousePos = {-1000.f, -1000.f};
        checkWaveButton();
        return;
    }
    this->updateMousePos();
    this->updateMouseState();
    this->checkWaveButton();

}

void GameplayUI::update(std::vector<std::unique_ptr<Tower>>& towers, float dt) {
    if (inspectedTrap && !waveManager->traps.at(inspectedTrap)) closeTrap();
    this->updateHealth();
    if (RightMouseClick()) cancelPurchase();
    else buyTower(towers,dt);
    this->updateCoinAmount();
    timeFill.setScale(waveManager->remainingFraction(), 1.f);
    if (displayedSeconds != waveManager->secondsUntilWave()) {
        displayedSeconds = waveManager->secondsUntilWave();
        countdown.setString("Wave " + std::to_string(waveManager->getWaveNumber()+1) +
                            " in " + std::to_string(displayedSeconds) + " s");
        countdown.setFillColor(displayedSeconds <= 5 ? sf::Color(255, 175, 65) : sf::Color::White);
        timeFill.setFillColor(displayedSeconds <= 5 ? sf::Color(255,93,42) : sf::Color(255,205,36));
        const auto bounds = countdown.getLocalBounds();
        countdown.setOrigin(bounds.left+bounds.width/2, bounds.top+bounds.height/2);
    }
    if (displayedWave != waveManager->getWaveNumber()) {
        displayedWave = waveManager->getWaveNumber();
        waveNumber.setString(std::to_string(displayedWave));
    }
    if (displayedScore != player->getScore()) {
        displayedScore = player->getScore();
        playerScore.setString(std::to_string(displayedScore));
    }

}

void GameplayUI::render(sf::RenderTarget* target) {
    target->draw(this->playerCoinsText);
    target->draw(this->playerHealthText);
    drawShop(*target);
    target->draw(this->coinAmount);
    if (this->waveManager->getWaveExists() == false) {
        this->startGameText.setFillColor(sf::Color::Yellow);
        target->draw(this->startGameText);
    }
    else {
        target->draw(this->waveNumberText);

    }
    target->draw(this->waveNumber);

    for (auto& health : this->healthSprites) {
        target->draw(health);
    }
    target->draw(coinSprite);
}

void GameplayUI::renderOverlay(sf::RenderTarget* target) {
    target->draw(this->waveIconSprite);

    target->draw(this->playerScore);
    target->draw(this->scoreText);
    if (displayedSeconds > 0) {
        target->draw(hourglass);
        target->draw(timeTrack);
        target->draw(timeFill);
        target->draw(countdown);
    }
}
