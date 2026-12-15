#include "states/GameState.h"
#include <charconv>
#include <cstdlib>
#include <random>

namespace {
const char* levels[] = {"Easy","Medium","Hard"};
}

GameState::GameState(sf::RenderWindow* renderWindow, TextureManager* texturesIn, SoundManager* audio) : State(renderWindow, texturesIn, audio),
      difficulty(font,{20,572,508,68},"",32),
      reroll(font,{548,572,390,68},"Reroll Map",36),
      startButton(font,{965,572,300,68},"Start",44,sf::Color::Yellow),
      back(font,{1005,642,220,44},"Return",32),
      previewHint("",font,18), upgradeUI(*texturesIn) {
    previewHint.setPosition(42,652);
    previewHint.setFillColor(sf::Color::Black);
    prepareBackground("GameStateBG");

	this->returnButton = std::make_unique<MenuUI>(font, sf::FloatRect(0,0,48,48), "X", 42);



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
	this->checkForQuit();

}

void GameState::simulateFrame(double seconds) {
    // Movement, collisions and attack cooldowns share one clock at every render rate.
    if (draft->active()) return;
    accumulated += seconds;
    constexpr float step = static_cast<float>(balance::tick);
    while (accumulated + 1e-9 >= balance::tick && player->getHealth() > 0) {
        accumulated -= balance::tick;
        waveManager->update(step);
        if (waveManager->choices()) {
            gameplayUI->pausePurchase();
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

	if (!preview) returnButton->update(this->mousePos);
	if (!preview && returnButton->isPressed()) {
		this->soundManager->getSound("ButtonClick").play();

		next = {Screen::Menu};
	}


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
    const int previousWave = waveManager->getWaveNumber();
    simulateFrame(dt);
    if (waveManager->getWaveNumber() != previousWave) soundManager->getSound("NextWave").play();

    if (waitForMouseUp && !sf::Mouse::isButtonPressed(sf::Mouse::Left)) waitForMouseUp = false;
    gameplayUI->pollInput(inputEnabled && !draft->active() && !waitForMouseUp);
    for (const auto& tower : towers) {
        tower->handleMouseInteraction(mousePos);
    }
    gameplayUI->update(towers);

	const auto elapsedSeconds = static_cast<int>(gameClock.getElapsedTime().asMicroseconds() / 1'000'000);
	if (checkForDefeat(elapsedSeconds)) {
		this->soundManager->getMusic("GameplayTheme").stop();
		this->soundManager->getMusic("GameoverTheme").play();
		this->soundManager->getMusic("GameoverTheme").setLoop(1);

		next = {Screen::GameOver, player->getScore(), elapsedSeconds / 60, elapsedSeconds % 60};
	} else if (next.screen == Screen::Menu) {
		soundManager->getMusic("GameplayTheme").stop();
		soundManager->getMusic("MainTheme").play();
		soundManager->getMusic("MainTheme").setLoop(true);
	}

}

void GameState::render(sf::RenderTarget* target)
{
	if (!target) {
		target = this->window;
	}


	target->draw(background);
	if (!preview) returnButton->render(target);
	if (map) map->render(target);
    if (debug && map) {
        target->draw(arrows);
        target->draw(diagnostics);
    }
    if (preview) {
        drawPreview(*target);
        return;
    }

	this->waveManager->render(target);

    if (!draft->active()) gameplayUI->render(target);
	for (const auto& tower : towers) {
		tower->render(target);
	}
    for (const auto& enemy : waveManager->getEnemies()) enemy->drawHealthOnHover(*target, mousePos);
    if (!draft->active()) gameplayUI->renderOverlay(target);
    upgradeUI.render(*target,mousePos,*draft,towers,*player,waveManager->choices(),showGlobals);
}

void GameState::regenerate(const MapGenerationConfig& config, const std::string& fallback) {
    if (!preview) return;
    difficulty.setLabel(std::string("Difficulty: ") + levels[static_cast<int>(level)]);
    seed = config.seed;
    auto route = MapGenerator::generate(config);
    fromFile = !route;
    if (fromFile) {
        std::cerr << "Generation failed for seed " << seed << ", loading " << fallback << '\n';
        try {
            map = std::make_unique<Map>(fallback,48.f,48.f,textureManager);
            if (map->getSize() != sf::Vector2i(28,15)) throw std::runtime_error("Expected 28 x 15 map");
        } catch (const std::runtime_error& error) {
            std::cerr << error.what() << '\n';
            map.reset();
            startButton.setEnabled(false);
            previewHint.setString("Map unavailable. Reroll or return to menu.");
            return;
        }
    } else {
        map = std::make_unique<Map>(std::move(*route),48.f,48.f,textureManager);
    }
    startButton.setEnabled(true);
    previewHint.setString("F3  -  Route and seed");
    buildOverlay();
}

void GameState::begin() {
    if (!preview || !map) return;
    const auto& profile = balance::profile(level);
    player = std::make_unique<Player>(profile.hp,0,profile.money);
    waveManager = std::make_unique<WaveManager>(map.get(),player.get(),textureManager,level);
    gameplayUI = std::make_unique<GameplayUI>(window,textureManager,soundManager,waveManager.get(),player.get(),map.get());
    draft = std::make_unique<UpgradeDraft>(*player,*waveManager,towers);
    preview = false;
    gameClock.restart();
}

void GameState::handleInput(sf::Event& e) {
    if (e.type == sf::Event::KeyReleased && e.key.code == sf::Keyboard::F3) debug = !debug;
    if (!preview && !draft->active() && e.type == sf::Event::KeyReleased && e.key.code == sf::Keyboard::G)
        showGlobals = !showGlobals;
    if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
    if (!preview) {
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

void GameState::drawPreview(sf::RenderTarget& target) const {
    // GameStateBG already includes the wooden HUD panel.
    difficulty.render(&target);
    reroll.render(&target);
    startButton.render(&target);
    back.render(&target);
    target.draw(previewHint);
}

void GameState::buildOverlay() {
    const auto source = fromFile ? std::string("map.txt") : "Seed " + std::to_string(seed);
    diagnostics = sf::Text(source + "   " + levels[static_cast<int>(level)],font,22);
    diagnostics.setOutlineThickness(2);
    diagnostics.setOutlineColor(sf::Color::Black);
    diagnostics.setPosition(80,7);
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
