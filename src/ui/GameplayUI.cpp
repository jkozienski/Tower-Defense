#include "resources/SpriteBatch.h"
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include "ui/GameplayUI.h"
#include "ui/DesignSystem.h"

GameplayUI::GameplayUI(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio,WaveManager* waves, Player* owner, Map* levelMap)
    : font(texturesIn->getFont()), window(renderWindow), waveManager(waves), player(owner), map(levelMap),
      textureManager(texturesIn), soundManager(audio) {
    updateCoinAmount();
    updateHealth();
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
        if (price != prices[i] || priceLabels[i].isEmpty()) {
            prices[i] = price;
            priceLabels[i] = std::to_string(price);
        }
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
    healthQuads.clear();
    healthSprites.resize(static_cast<std::size_t>(count));
    const auto& icons = textureManager->getUIAtlas()[Sheet::General];
    const float step = std::min(20.f,116.f/float(count));
    const float first = 212.f - step*float(count-1)/2;
    for (int i=0; i<count; ++i) {
        const int remaining = displayedHealth - 2*i;
        auto& heart = healthSprites[static_cast<std::size_t>(i)];
        heart = icons.sprite(remaining>=2 ? "heart" : remaining==1 ? "half" : "empty");
        const float scale = step/heart.getLocalBounds().width;
        heart.setScale(scale,scale);
        heart.setPosition(std::round(first+float(i)*step),17);
        SpriteBatch::appendQuad(healthQuads,heart);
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
            buildSites.append(sf::Vertex(v,placingTrap ? sf::Color(12,169,121,125) : sf::Color(24,146,69,55)));
    };
    if (placingTrap) {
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
    return selection && targetCell && player->getCoins()+paid >= itemPrice({placingTrap,*selection});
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
        if (previous && (!placingTrap || std::find(freeCells.begin(),freeCells.end(),*previous) != freeCells.end())) {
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
    previewVisible = mousePos.y >= barHeight && mousePos.y < tabsTop && mousePos.x >= 0 &&
                     mousePos.x < window->getView().getSize().x;
    previewRange.setPosition(preview.getPosition());
}

void GameplayUI::buyTower(std::vector<std::unique_ptr<Tower>>& towers, float dt) {
    if (turretSelected()) {
        if (tabBox(false).contains(mousePos) || tabBox(true).contains(mousePos)) {
            cancelPurchase();
            trapTab = tabBox(true).contains(mousePos);
            closeTrap();
            return;
        }
        for (std::size_t slot=0; slot<slotCount(); ++slot) {
            if (!itemBox(slot).contains(mousePos)) continue;
            const auto [trap,i] = slotItem(slot);
            placingTrap = trap;
            player->increaseCoins(paid);
            clearSelection();
            closeTrap();
            selection = i;
            const int price = itemPrice({placingTrap,i});
            paid = player->getCoins() >= price ? price : 0;
            player->decreaseCoins(paid);
            if (placingTrap) {
                preview = trapIcons[i];
            } else {
                const auto& atlas = textureManager->getWorldAtlas().towers;
                preview = Tower::foundation(atlas,i);
                previewTop = Tower::mount(atlas,i);
            }
            const float radius = placingTrap ? balance::traps[i].radius : static_cast<float>(balance::towers[i].radius)*player->globals().factor(upgrades::Range);
            previewRange.setRadius(radius);
            previewRange.setOrigin(radius,radius);
            previewRange.setPointCount(64);
            previewRange.setOutlineThickness(-2);
            highlight.setOutlineThickness(-3);
            if (!placingTrap) refreshSites(towers);
            break;
        }
    }
    if (!selection) return;
    if (placingTrap) refreshSites(towers);
    updatePlacement(dt);
    const bool valid = canBuy();
    const sf::Color tint = valid ? sf::Color(30,232,88) : sf::Color(255,52,55);
    preview.setColor((placingTrap ? trapIcons[*selection].getColor() : sf::Color::White) *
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
    if (placingTrap) {
        auto& field = waveManager->traps;
        const auto i = field.indexAt({targetCell->left+targetCell->width/2,targetCell->top+targetCell->height/2});
        if (!field.place(i,static_cast<TrapKind>(*selection),waveManager->getEnemies())) return;
    } else {
        auto tower = createTower(*selection);
        tower->setPosition(targetCell->left,targetCell->top);
        towers.push_back(std::move(tower));
    }
    player->decreaseCoins(itemPrice({placingTrap,*selection})-paid);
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
    if (!placingTrap) {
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


void GameplayUI::initTurretSprites() {
    for (std::size_t i=0; i<menuTowers.size(); ++i) {
        auto& icon = menuTowers[i];
        icon = textureManager->getWorldAtlas().towers.sprite(Tower::art[i].icon);
        icon.setScale(.132f,.132f);
        const auto area = itemBox(i);
        icon.setPosition(area.left+area.width/2,area.top+46);
    }
}

void GameplayUI::checkWaveButton() {
    if (waveButton.contains(mousePos) && mouseLeftPressed && !mouseLeftPressedLastFrame &&
        !waveManager->getWaveExists()) {
        waveManager->startNewWave();
        soundManager->getSound("NextWave").play();
    }
}

void GameplayUI::pollInput(bool enabled) {
    if (!enabled) {
        // Discard pending releases so returning cannot buy or cancel a tower.
        mouseLeftPressed = mouseLeftPressedLastFrame = false;
        mouseRightPressed = mouseRightPressedLastFrame = false;
        mousePos = {-1000.f, -1000.f};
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
}

void GameplayUI::drawWave(sf::RenderTarget& target) const {
    ui::Canvas c(target,textureManager->getUIAtlas(),font);
    const bool active = waveManager->getWaveExists();
    const int seconds = waveManager->secondsUntilWave();
    const auto color = seconds>0 && seconds<=5 ? ui::theme::bad : ui::theme::gold;
    const auto status = active ? std::to_string(waveManager->getEnemies().size())+" left" :
        seconds ? "Next wave  00:"+std::string(seconds<10 ? "0" : "")+std::to_string(seconds) :
        "Next wave "+std::to_string(waveManager->getWaveNumber()+1);
    c.panel(waveStatus,5);
    c.text(waveStatus,status,14,color);
    if (seconds) c.progress(waveTrack,waveManager->remainingFraction(),color);
    const auto state = active ? ui::State::Disabled : !waveButton.contains(mousePos) ?
        ui::State::Normal : mouseLeftPressed ? ui::State::Pressed : ui::State::Hover;
    c.button(waveButton,"",ui::Tone::Green,state);
    c.text({waveButton.left+35,waveButton.top+(state==ui::State::Pressed ? 2 : 0),161,waveButton.height},
           active ? "In battle" : "Start Wave",15,active ? ui::theme::muted : ui::theme::paper);
    c.icon({Sheet::General,active ? "skull" : "swords"},{waveButton.left+11,waveButton.top+11,26,26});
}

void GameplayUI::render(sf::RenderTarget& target, bool globals) const {
    ui::Canvas c(target,textureManager->getUIAtlas(),font);
    for (float x : {137.f,371.f,539.f,700.f,876.f,1084.f})
        c.icon({Sheet::Decor,"gold"},{x-4,13,8,8});
    c.icon({Sheet::General,"crystal"},{557,5,24,24});
    c.text({583,0,100,barHeight},std::to_string(waveManager->crystalsEarned())+" CP",15,{119,236,255});
    target.draw(healthQuads,&textureManager->getUIAtlas()[Sheet::General].texture());
    c.text({276,0,86,barHeight},std::to_string(player->getHealth())+"/"+std::to_string(player->getMaxHP()),
           15,ui::theme::paper);
    c.icon({Sheet::Combat,"gold"},{392,5,24,24});
    c.text({419,0,114,barHeight},std::to_string(player->getCoins()),15,ui::theme::gold,true);
    c.icon({Sheet::General,"flag"},{720,5,24,24});
    c.text({748,0,122,barHeight},"Wave "+std::to_string(waveManager->getWaveNumber()),
           15,ui::theme::paper,true);
    c.icon({Sheet::General,"trophy"},{895,5,24,24});
    c.text({924,0,154,barHeight},std::to_string(player->getScore()),15,ui::theme::gold,true);
    c.icon({Sheet::Combat,"global"},{1096,3,28,28});
    c.text({1126,0,160,barHeight},"G - Upgrades",15,globals ? ui::theme::good : ui::theme::gold);
    drawShop(target);
    drawWave(target);
}
