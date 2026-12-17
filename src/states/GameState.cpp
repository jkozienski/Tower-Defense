#include "states/GameState.h"
#include "resources/SpriteBatch.h"
#include "ui/MenuFrame.h"
#include <charconv>
#include <cstdlib>
#include <random>
#include <fstream>
#include <algorithm>

namespace {
const char* levels[] = {"Easy","Medium","Hard"};
const sf::FloatRect battlefield(39,39,1218,479);
}

GameState::GameState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio,
                     meta::Profile& account, std::filesystem::path settings)
    : State(renderWindow, texturesIn, audio), progression(account),
      difficulty(font,{332,564,288,84},"",17),
      reroll(font,{636,564,246,84},"Reroll Map",17),
      startButton(font,{898,564,276,84},"Start Game",17),
      back(font,{102,564,214,84},"Return",17),
      upgradeUI(*texturesIn), preferences(std::move(settings)),
      menu(font,{4,0,120,GameplayUI::barHeight},"",14,sf::Color::Yellow),
      resume(font,{394,226,508,60},"Resume",34,sf::Color::White),
      numbers(font,{354,302,588,60},"",28,sf::Color::White),
      quieter(font,{422,378,62,60},"-",38,sf::Color::Yellow),
      louder(font,{812,378,62,60},"+",38,sf::Color::Yellow),
      leave(font,{354,454,588,60},"Return to Main Menu",28,sf::Color::White) {
    int enabled = 1;
    if (std::ifstream(preferences) >> enabled && (enabled == 0 || enabled == 1))
        damageText.setEnabled(enabled != 0);
    updateLabels();

    seed = std::random_device{}();
    if (const char* value = std::getenv("TD_SEED")) {
        const auto end = value + std::char_traits<char>::length(value);
        std::uint32_t requested{};
        auto parsed = std::from_chars(value,end,requested);
        if (parsed.ec != std::errc{} || parsed.ptr != end)
            std::cerr << "Invalid TD_SEED, using " << seed << '\n';
        else seed = requested;
    }
    regenerate(MapGenerationConfig::preset(level,seed));

	this->soundManager->getMusic("MainTheme").stop();

	this->soundManager->getMusic("GameplayTheme").play();
	this->soundManager->getMusic("GameplayTheme").setLoop(1);

}

bool GameState::checkForDefeat(int elapsedSeconds) {
	// Sample once per whole second. A slow frame needs only one current HP check.
	if (elapsedSeconds <= lastHealthCheckSecond) return false;
	lastHealthCheckSecond = elapsedSeconds;
	return player->getHealth() <= 0;
}


void GameState::updateKeybinds(const float&)
{
    // Escape is handled once on KeyPressed so holding it cannot also leave the game.

}

void GameState::simulateFrame(double seconds) {
    // Movement, collisions and attack cooldowns share one clock at every render rate.
    if (paused || draft->active()) return;
    accumulated += seconds;
    constexpr float step = static_cast<float>(balance::tick);
    while (accumulated + 1e-9 >= balance::tick && player->getHealth() > 0) {
        accumulated -= balance::tick;
        damageText.updateEffects(step);
        waveManager->update(step);
        if (waveManager->choices()) {
            gameplayUI->pausePurchase();
            gameplayUI->closeTrap();
            showGlobals = false;
            draft->prepare();
            accumulated = 0;
            break;
        }
        for (const auto& tower : towers) tower->update(step);
    }
    if (player->getHealth() <= 0) accumulated = 0;
}

void GameState::update(const float& dt)
{
	this->updateMousePos();
	this->updateKeybinds(dt);

    if (paused && next.screen == Screen::Stay) {
        for (auto* control : {&resume,&numbers,&quieter,&louder,&leave}) control->update(mousePos);
        return;
    }
    if (!preview) menu.update(mousePos);

    if (preview) {
        difficulty.update(mousePos);
        reroll.update(mousePos);
        startButton.update(mousePos);
        back.update(mousePos);
        if (next.screen == Screen::Menu) {
            soundManager->getMusic("GameplayTheme").stop();
            soundManager->getMusic("MainTheme").play();
        }
        return;
    }
    if (next.screen == Screen::Menu) {
        soundManager->getMusic("GameplayTheme").stop();
        soundManager->getMusic("MainTheme").play();
        soundManager->getMusic("MainTheme").setLoop(true);
        return;
    }
    damageText.update(dt);
    upgradeUI.updateHover(mousePos);
    const int previousWave = waveManager->getWaveNumber();
    const auto previousCP = waveManager->crystalsEarned();
    rewardTime -= dt;
    simulateFrame(dt);
    if (waveManager->crystalsEarned()>previousCP) {
        rewardAmount = waveManager->crystalsEarned()-previousCP;
        rewardTime = 4;
    }
    if (waveManager->getWaveNumber() != previousWave) soundManager->getSound("NextWave").play();

    if (waitForMouseUp && !sf::Mouse::isButtonPressed(sf::Mouse::Left)) waitForMouseUp = false;
    gameplayUI->pollInput(inputEnabled && !draft->active() && !waitForMouseUp);
    for (const auto& tower : towers) {
        tower->handleMouseInteraction(gameplayUI->placing() ? sf::Vector2f(-1000,-1000) : mousePos);
    }
    gameplayUI->update(towers,dt);

	const auto elapsedSeconds = static_cast<int>((gameClock.getElapsedTime()-pausedTime).asMicroseconds() / 1'000'000);
	if (checkForDefeat(elapsedSeconds)) {
		this->soundManager->getMusic("GameplayTheme").stop();
		this->soundManager->getMusic("GameoverTheme").play();
		this->soundManager->getMusic("GameoverTheme").setLoop(1);

		next = {Screen::GameOver, player->getScore(), elapsedSeconds / 60, elapsedSeconds % 60, waveManager->crystalsEarned(), waveManager->getWaveNumber()};
	}

}

void GameState::render(sf::RenderTarget* target)
{
	if (!target) {
		target = this->window;
	}


    if (preview) {
        drawPreview(*target);
        return;
    }
    ui::Canvas c(*target,textureManager->getUIAtlas(),font);
    target->clear(ui::theme::ground);
    drawBattlefield(*target);

    gameplayUI->drawTraps(*target);
    for (std::size_t i=0; i<towers.size(); ++i)
        towers[i]->drawRange(*target,upgradeUI.selected(i) && !gameplayUI->placing());
    this->waveManager->render(target,towers);
    {
        SpriteBatch batch(*target,worldSprites);
        for (const auto& tower : towers) tower->drawEffects(batch);
    }
    damageText.drawEffects(*target,textureManager->getWorldAtlas());

    if (gameplayUI->placing()) gameplayUI->renderPlacement(*target);
    else for (const auto& enemy : waveManager->getEnemies()) enemy->drawHealthOnHover(*target, mousePos);
    damageText.render(*target);
    c.panel({0,0,1296,GameplayUI::barHeight},6);
    c.panel({0,GameplayUI::shopTop,1296,720-GameplayUI::shopTop},7);
    menu.renderButton(c,ui::Tone::Wood);
    c.icon({Sheet::General,"menu"},{11,6,22,22});
    c.text({31,menu.isPressed() ? 2.f : 0.f,82,GameplayUI::barHeight},"Menu",14);
    if (!draft->active()) {
        gameplayUI->render(*target,showGlobals && !gameplayUI->placing());
        drawHudStatus(c);
    }
    if (!gameplayUI->placing() && !gameplayUI->showingTrap()) upgradeUI.render(*target,mousePos,*draft,towers,*player,waveManager->choices(),showGlobals);
    if (draft->active() && (rewardTime>0 || progression.failed())) {
        const bool failed = progression.failed();
        c.text({493,0,310,38},failed ? "Progress not saved" : "+"+std::to_string(rewardAmount)+" CP",
               ui::theme::body,failed ? ui::theme::bad : sf::Color(119,236,255));
    }
    if (!draft->active() && !upgradeUI.inspecting() && !showGlobals)
        gameplayUI->drawInfo(*target);
    if (paused) renderPause(*target);
}

void GameState::drawHudStatus(const ui::Canvas& c) const {
    const ui::Box message{714,GameplayUI::tabsTop,566,30};
    if (!debug && !progression.failed() && rewardTime<=0 && !gameplayUI->placing() &&
        !upgradeUI.inspecting() && !gameplayUI->showingTrap() && !player->globals()[upgrades::Discount]) return;
    c.panel(message,7);
    if (progression.failed()) {
        c.text(message,"Progress not saved",16,ui::theme::bad);
    } else if (rewardTime>0) {
        c.text(message,"+"+std::to_string(rewardAmount)+" CP",16,sf::Color(119,236,255));
    } else if (debug) {
        c.text(message,diagnostics,16,ui::theme::gold);
    } else if (gameplayUI->shortOfGold()) {
        c.text(message,"Not enough gold   /   Esc to cancel",15,ui::theme::bad);
    } else if (gameplayUI->placing()) {
        c.text(message,"Esc / Right click to cancel",16,ui::theme::gold);
    } else if (upgradeUI.inspecting() || gameplayUI->showingTrap()) {
        c.text(message,"Esc to close details",16);
    } else {
        const int discount = player->globals()[upgrades::Discount];
        if (discount) {
            c.icon({Sheet::Combat,"discount"},{831,593,24,24});
            c.text(message,"Build cost -"+std::to_string(discount)+"%",16,ui::theme::good);
        }
    }
}

void GameState::positionStructures() {
    const auto& structures = textureManager->getWorldAtlas().structures;
    // Both maps enter from the left and exit beyond the right edge of the view.
    // Align the doorways with the visible road, keeping the simulation endpoints intact.
    cave = structures.sprite("cave_E");
    cave.setScale(.155f,.155f);
    cave.setPosition(battlefield.left+5.f, map->getPathTile().y+4.f);

    gate = structures.sprite("gate_W");
    // The west-facing atlas anchor is on the battlements, above the doorway.
    gate.setOrigin(135.f,285.f);
    gate.setScale(.173f,.173f);
    gate.setPosition(battlefield.left+battlefield.width-7.f, map->getEndTilePosition().y);
}

void GameState::buildDecorations() {
    const auto& world = textureManager->getWorldAtlas();
    const char* const trees[] = {"pine1","pine2","pine3","pine4","pine5","pine6","oak1","oak2","oak3"};
    const char* const plants[] = {"bush","shrub","fern","white","yellow","red","mushrooms","stump_leaf","log_moss"};
    const char* const rocks[] = {"rock","boulder","cluster","stone"};
    std::minstd_rand rng(seed);
    const float w = map->getWidthTile(), h = map->getHeightTile();
    const auto size = map->getSize();
    for (int y = 0; y < size.y; ++y) {
        for (int x = 0; x < size.x; ++x) {
            if (map->getGrid()[y][x] != '.') continue;
            const sf::Vector2f cell(float(x)*w,float(y)*h);
            if (!battlefield.contains(cell) || !battlefield.contains(cell+sf::Vector2f(w-1,h-1))) continue;
            bool nearRoad = false;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    const char tile = map->getTile(float(x+dx),float(y+dy));
                    if (tile == 'T' || tile == 'X' || tile == 'E') nearRoad = true;
                }
            const bool edge = x == 1 || x == size.x-3 || y == 1 || y == size.y-6;
            if (rng()%100 >= (nearRoad ? 8u : edge ? 78u : 27u)) continue;
            const bool tree = !nearRoad && rng()%100 < (edge ? 80u : 48u);
            const bool rock = !tree && rng()%3 == 0;
            auto sprite = rock ? world.environment.sprite(rocks[rng()%std::size(rocks)])
                        : world.vegetation.sprite(tree ? trees[rng()%std::size(trees)]
                                                     : plants[rng()%std::size(plants)]);
            const auto rect = sprite.getTextureRect();
            const float scale = std::min(w/float(rect.width),h/float(rect.height))
                              * (tree ? 1.f : nearRoad ? .48f : .76f);
            sprite.setScale(scale,scale);
            sprite.setOrigin(float(rect.width)*.5f,float(rect.height)*.5f);
            sprite.setPosition(cell + sf::Vector2f(w,h)*.5f);
            decorations.push_back({cell,sprite});
        }
    }
}

void GameState::drawDecorations(sf::RenderTarget& target) {
    SpriteBatch batch(target,worldSprites);
    for (const auto& item : decorations) {
        const auto occupied = [&](const auto& tower) { return tower->getPosition() == item.cell; };
        if (std::any_of(towers.begin(),towers.end(),occupied)) continue;
        // Project the same silhouette onto the soil, inside its original cell.
        auto shadow = item.sprite;
        const auto bounds = shadow.getGlobalBounds();
        shadow.scale(.78f,.18f);
        shadow.move(.06f*bounds.width,.38f*bounds.height);
        shadow.setColor({27,24,12,105});
        batch.draw(shadow);
        batch.draw(item.sprite);
    }
}

void GameState::regenerate(const MapGenerationConfig& config, const std::string& fallback) {
    if (!preview) return;
    decorations.clear();
    difficulty.setLabel(std::string("Difficulty: ") + levels[static_cast<int>(level)]);
    seed = config.seed;
    auto route = MapGenerator::generate(config);
    fromFile = !route;
    if (fromFile) {
        std::cerr << "Generation failed for seed " << seed << ", loading " << fallback << '\n';
        try {
            map = std::make_unique<Map>(fallback,48.f,48.f,textureManager,battlefield);
            if (map->getSize() != sf::Vector2i(28,15)) throw std::runtime_error("Expected 28 x 15 map");
        } catch (const std::runtime_error& error) {
            std::cerr << error.what() << '\n';
            map.reset();
            startButton.setEnabled(false);
            return;
        }
    } else {
        map = std::make_unique<Map>(std::move(*route),48.f,48.f,textureManager,battlefield);
    }
    positionStructures();
    buildDecorations();
    startButton.setEnabled(true);
    mapSource = fromFile ? "map.txt" : "Seed " + std::to_string(seed);
    routeLength = std::to_string(map->getPathDistance()) + " steps";
    buildOverlay();
}

void GameState::begin() {
    if (!preview || !map) return;
    const auto& profile = balance::profile(level);
    map->configureBuildArea({0,GameplayUI::barHeight,window->getView().getSize().x,
                             GameplayUI::tabsTop-GameplayUI::barHeight},
                            cave.getGlobalBounds(),gate.getGlobalBounds());
    player = std::make_unique<Player>(profile.hp,0,profile.money,progression.levels);
    waveManager = std::make_unique<WaveManager>(map.get(),player.get(),textureManager,level,progression,&damageText,seed);
    gameplayUI = std::make_unique<GameplayUI>(window,textureManager,soundManager,waveManager.get(),player.get(),map.get());
    draft = std::make_unique<UpgradeDraft>(*player,*waveManager,towers);
    preview = false;
    gameClock.restart();
}

void GameState::updateLabels() {
    numbers.setLabel(damageText.enabled() ? "Damage Numbers: ON" : "Damage Numbers: OFF");
}

void GameState::pauseGame() {
    paused = true;
    pauseClock.restart();
    gameplayUI->pollInput(false);
    soundManager->getSound("ButtonClick").play();
}

void GameState::unpause() {
    pausedTime += pauseClock.getElapsedTime();
    paused = false;
    waitForMouseUp = true;
}

void GameState::pauseClick(sf::Vector2f pos) {
    if (resume.contains(pos)) {
        unpause();
    } else if (numbers.contains(pos)) {
        damageText.setEnabled(!damageText.enabled());
        std::ofstream file(preferences);
        if (!(file << damageText.enabled() << std::endl))
            std::cerr << "Cannot save damage number preference\\n";
    } else if (quieter.contains(pos) || louder.contains(pos)) {
        const float amount = louder.contains(pos) ? 5.f : -5.f;
        soundManager->setVolume(std::clamp(soundManager->getSound("Cancel").getVolume()+amount,0.f,100.f));
    } else if (leave.contains(pos)) {
        next = {Screen::Menu};
    } else return;
    updateLabels();
    soundManager->getSound("ButtonClick").play();
}

void GameState::renderPause(sf::RenderTarget& target) const {
    sf::RectangleShape shade({1296,720});
    shade.setFillColor({12,8,6,158});
    target.draw(shade);
    ui::Canvas c(target,textureManager->getUIAtlas(),font);
    c.panel({310,106,676,454});
    c.icon({Sheet::Decor,"banner"},{302,70,692,82});
    c.text({452,84,392,54},"Paused",34,ui::theme::gold);
    for (float x : {405.f,849.f})
        c.icon({Sheet::General,"pause"},{x,90,42,42});
    c.icon({Sheet::General,"flag"},{437,166,36,36});
    c.text({476,164,154,40},"Wave "+std::to_string(waveManager->getWaveNumber()),18);
    c.icon({Sheet::General,"crystal"},{665,166,36,36});
    c.text({704,164,158,40},"+"+std::to_string(waveManager->crystalsEarned())+" CP",18,{119,236,255});
    resume.renderButton(c,ui::Tone::Green);
    numbers.renderButton(c,ui::Tone::Wood);
    quieter.renderButton(c,ui::Tone::Gold);
    louder.renderButton(c,ui::Tone::Gold);
    const auto audio=std::lround(soundManager->getSound("Cancel").getVolume());
    c.icon({Sheet::General,audio ? "sound" : "mute"},{521,389,38,38});
    c.text({560,384,215,48},"Audio "+std::to_string(audio)+"%",18);
    leave.renderButton(c,ui::Tone::Red);
}

void GameState::handleInput(sf::Event& e) {
    if (paused) {
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
            pauseClick(window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y}));
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape)
            unpause();
        return;
    }
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
        if (gameplayUI && gameplayUI->placing()) gameplayUI->cancelPurchase();
        else if (gameplayUI && gameplayUI->showingTrap()) gameplayUI->closeTrap();
        else if (upgradeUI.inspecting()) upgradeUI.closeStats();
        else if (preview) next = {Screen::Menu};
        else if (showGlobals) showGlobals = false;
        else pauseGame();
        return;
    }
    if (e.type == sf::Event::KeyReleased && e.key.code == sf::Keyboard::F3) debug = !debug;
    if (!preview && !draft->active() && e.type == sf::Event::KeyReleased && e.key.code == sf::Keyboard::G)
    {
        upgradeUI.closeStats();
        gameplayUI->closeTrap();
        showGlobals = !showGlobals;
    }
    if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
    if (!preview) {
        if (menu.contains(window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y}))) {
            pauseGame();
            return;
        }
        if (!draft->active() && !gameplayUI->placing()) {
            const auto click = window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y});
            const bool handled = gameplayUI->showingTrap()
                ? gameplayUI->inspectTrap(click) || upgradeUI.inspect(click,towers)
                : upgradeUI.inspect(click,towers) || gameplayUI->inspectTrap(click);
            if (handled) {
                showGlobals = false;
                waitForMouseUp = true;
                return;
            }
        }
        if (draft->active() && upgradeUI.click(window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y}),*draft,towers)) {
            soundManager->getSound("ButtonClick").play();
            waitForMouseUp = true;
        }
        return;
    }
    const auto pos = window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y});
    if (back.contains(pos)) {
        next = {Screen::Menu};
    } else if (difficulty.contains(pos)) {
        level = static_cast<Difficulty>((static_cast<int>(level)+1)%3);
        regenerate(MapGenerationConfig::preset(level,seed));
    } else if (reroll.contains(pos)) {
        regenerate(MapGenerationConfig::preset(level,seed+1));
    } else if (startButton.contains(pos)) begin();
    else return;
    soundManager->getSound("ButtonClick").play();
}

void GameState::drawBattlefield(sf::RenderTarget& target) {
    if (!map) return;
    map->render(&target,!preview);
    if (preview || !gameplayUI->placing()) drawDecorations(target);
    target.draw(cave);
    target.draw(gate);
    if (debug) target.draw(arrows);
}

void GameState::drawPreview(sf::RenderTarget& target) {
    ui::Canvas c(target,textureManager->getUIAtlas(),font);
    ui::menuFrame(target,c,"Map Selection","map");
    if (map) {
        // Keep the fitted viewport (including letterboxing) and scale both axes equally.
        const auto original = target.getView();
        auto miniature = original;
        constexpr float scale = 0.8f;
        const sf::Vector2f center{battlefield.left+battlefield.width/2,
                                  battlefield.top+battlefield.height/2};
        miniature.setSize(original.getSize()/scale);
        miniature.setCenter(center+(original.getCenter()-sf::Vector2f(648,306))/scale);
        target.setView(miniature);
        drawBattlefield(target);
        target.setView(original);

        c.icon({Sheet::General,"check"},{138,509,44,44});
        c.text({184,509,168,44},"Selected",ui::theme::body,ui::theme::good);
        c.icon({Sheet::General,"dice"},{366,509,44,44});
        c.text({414,509,302,44},mapSource,ui::theme::body,ui::theme::gold,true);
        c.icon({Sheet::General,"flag"},{722,509,44,44});
        c.text({770,509,154,44},routeLength,ui::theme::body,ui::theme::paper,true);
        c.text({938,509,226,44},debug ? "F3  Hide route" : "F3  Show route",
               ui::theme::body,debug ? ui::theme::gold : ui::theme::paper);
    } else {
        c.icon({Sheet::General,"warning"},{600,200,96,96});
        c.text({180,310,936,52},"Map unavailable",ui::theme::heading,ui::theme::bad);
        c.text({180,368,936,40},"Reroll or return to menu.");
    }
    back.renderButton(c,ui::Tone::Wood);
    difficulty.renderButton(c,ui::Tone::Wood);
    reroll.renderButton(c,ui::Tone::Wood);
    startButton.renderButton(c,ui::Tone::Gold);
}

void GameState::buildOverlay() {
    diagnostics = mapSource + "   " + levels[static_cast<int>(level)];
    arrows.clear();
    const auto& points = map->waypoints();
    auto vertex = [&](sf::Vector2f v) { arrows.append(sf::Vertex(v,sf::Color::Yellow)); };
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto p = points[i];
        vertex(p+sf::Vector2f(-4,3));
        vertex(p+sf::Vector2f(4,3));
        vertex(p+sf::Vector2f(0,-4));
        if (i+1 == points.size()) break;
        const auto d = points[i+1]-p;
        const sf::Vector2f side(-d.y/10,d.x/10);
        vertex(p+d*0.68f);
        vertex(p+d*0.36f+side);
        vertex(p+d*0.36f-side);
    }
}
