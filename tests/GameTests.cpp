#include "core/Game.h"
#include "states/GameState.h"
#include "states/GameOverState.h"
#include "states/HighScoreState.h"
#include "states/MainMenu.h"
#include "states/OptionsState.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyHard.h"

#include <chrono>
#include <cstdlib>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace fs = std::filesystem;

// Keep checks active under NDEBUG.
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(\
    std::to_string(__LINE__) + ": " #expr); } while (false)

void testPlayer() {
    Player player(10, 0, 500);
    player.decreaseCoins(125);
    CHECK(player.getCoins() == 375);
    player.decreaseCoins(400);
    player.decreaseHealth(11);
    CHECK(player.getHealth() == 0 && player.getCoins() == 0);
    player.increaseCoins(9);
    player.increaseScore(75);
    player.increaseHealth(1);
    CHECK(player.getHealth() == 1 && player.getCoins() == 9 && player.getScore() == 75);
}

struct GameTests {
    Game game;

    GameState& start() {
        game.applyTransition({Screen::Gameplay});
        auto& play = dynamic_cast<GameState&>(*game.activeState);
        play.begin();
        return play;
    }

    void routes() {
        for (int level = 0; level < 3; ++level) {
            double total = 0, slowest = 0;
            int success = 0, left = 0;
            std::vector<int> lengths, sites;
            for (unsigned i = 0; i < 400; ++i) {
                auto c = MapGenerationConfig::preset(static_cast<Difficulty>(level),400u*static_cast<unsigned>(level)+i);
                auto before = std::chrono::steady_clock::now();
                auto r = MapGenerator::generate(c);
                double ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();
                total += ms;
                slowest = std::max(slowest,ms);
                if (!r) continue;
                ++success;
                CHECK(r->grid[1][16] == 'S');
                auto repeat = MapGenerator::generate(c);
                CHECK(repeat && repeat->grid == r->grid);
                auto checked = MapGenerator::validate(r->grid);
                CHECK(checked.cells == r->cells);
                CHECK(r->cells.front().x == 0 && r->cells.back().x == 27);
                int length = static_cast<int>(r->cells.size())-1;
                CHECK(length >= c.minLength && length <= c.maxLength);
                CHECK(r->sites >= c.minSites && r->sites <= c.maxSites);
                lengths.push_back(length);
                sites.push_back(r->sites);
                int turns = 0, run = 0;
                sf::Vector2i last{};
                for (std::size_t j = 1; j < r->cells.size(); ++j) {
                    auto d = r->cells[j]-r->cells[j-1];
                    if (d.x < 0) ++left;
                    if (j > 1 && d != last) {
                        CHECK(run >= c.minSegment);
                        ++turns;
                        run = 0;
                    }
                    last = d;
                    ++run;
                }
                CHECK(run >= c.minSegment && turns >= c.minTurns && turns <= c.maxTurns);
            }
            CHECK(success && left);
            std::cout << level << " generated " << success << "/400 avg/max ms " << total/400 << "/" << slowest;
            for (auto* values : {&lengths,&sites}) {
                std::sort(values->begin(),values->end());
                std::cout << " min/median/max " << values->front() << "/" << values->at(values->size()/2) << "/" << values->back();
            }
            std::cout << std::endl;
            CHECK(success == 400);
        }
        std::istringstream corner("XTT\nS.T\nSSE\n\n\n");
        CHECK(MapGenerator::read(corner).sites == 1);
        for (auto text : {"XTE\n..", "XTE\n\n...", "XTE\n.T.", "XT.E", "XTE..\n...TT\n...TT"}) {
            std::istringstream input(text);
            bool rejected = false;
            try { MapGenerator::read(input); } catch (const std::runtime_error&) { rejected = true; }
            CHECK(rejected);
        }
        game.applyTransition({Screen::Gameplay});
        auto& play = dynamic_cast<GameState&>(*game.activeState);
        auto click = [&](int x) {
            sf::Event e{};
            e.type = sf::Event::MouseButtonPressed;
            e.mouseButton = {sf::Mouse::Left,x,610};
            play.handleInput(e);
        };
        auto config = MapGenerationConfig::preset(Difficulty::Normal,42);
        config.attempts = 0;
        play.regenerate(config,"assets/maps/missing.txt");
        click(1000);
        CHECK(play.preview && !play.map && !play.waveManager);
        game.render();
        play.regenerate(config);
        CHECK(play.fromFile && play.map->getPathDistance() == 32);
        click(700);
        CHECK(play.seed == 43 && !play.fromFile && play.level == Difficulty::Normal);
        click(150);
        CHECK(play.level == Difficulty::Hard && play.preview && !play.gameplayUI);
        sf::Event key{};
        key.type = sf::Event::KeyReleased;
        key.key.code = sf::Keyboard::F3;
        CHECK(!play.debug);
        game.dispatchEvent(key, false);
        game.dispatchEvent(key, true);
        CHECK(!play.debug && game.waitForRelease);
        game.waitForRelease = false;
        play.handleInput(key);
        CHECK(play.debug);
        game.render();
        auto* map = play.map.get();
        const auto& points = map->waypoints();
        for (std::size_t j = 0; j+1 < points.size(); ++j) {
            auto arrow = play.arrows[6*j+3].position-play.arrows[6*j+4].position;
            auto d = points[j+1]-points[j];
            CHECK(arrow.x*d.x+arrow.y*d.y > 0);
        }
        click(1000);
        click(700);
        click(150);
        CHECK(!play.preview && play.map.get() == map && play.seed == 43 && play.level == Difficulty::Hard);
        auto& ui = *play.gameplayUI;
        ui.mousePos = ui.waveIconSprite.getPosition() + sf::Vector2f(5,5);
        ui.mouseLeftPressedLastFrame = ui.mouseLeftPressed;
        ui.mouseLeftPressed = true;
        ui.checkWaveButton();
        play.waveManager->update(120.f);
        CHECK(play.waveManager->getWaveNumber() == 0 && play.waveManager->getEnemies().empty());
        purchases(play);
        CHECK(!play.waveManager->getWaveExists());
        ui.mousePos = ui.waveIconSprite.getPosition() + sf::Vector2f(5,5);
        ui.mouseLeftPressedLastFrame = false;
        ui.mouseLeftPressed = true;
        ui.checkWaveButton();
        CHECK(play.waveManager->getWaveNumber() == 1);
        game.render();
        play.handleInput(key);
        CHECK(!play.debug);
        auto& enemy = *play.waveManager->getEnemies().front();
        const sf::Vector2f offset(24,24);
        CHECK(enemy.getPosition()+offset == points.front());
        for (int fps : {30,60,144}) {
            auto pos = points.front()-offset;
            EnemyEasy unit(pos,25,100,10,160,5,50,map,&game.textureManager,play.player.get());
            for (int frame = 0; frame < 3*fps; ++frame) unit.update(1.f/static_cast<float>(fps));
            auto delta = unit.getPosition()+offset-points[10];
            CHECK(std::abs(delta.x)+std::abs(delta.y) < 0.001f);
            CHECK(std::abs(unit.getRemainingDistance()-(map->getPathDistance()*48-480)) < 0.001);
        }
        enemy.setSpeed(4800);
        enemy.update(0.125f);
        CHECK(enemy.getPosition()+offset == (points[12]+points[13])/2.f);
        enemy.update(50);
        enemy.update(50);
        CHECK(enemy.getFinished() && enemy.getPathProgress() == 1 && play.player->getHealth() == 4);
    }

    void waves() {
        auto& play = start();
        auto& manager = *play.waveManager;
        CHECK(play.map->getPathDistance() >= 41 && play.map->getPathDistance() <= 48);
        for (int n = 1; n <= 100; ++n) {
            manager.startNewWave();
            manager.startNewWave();
            CHECK(manager.getWaveNumber() == n);
            CHECK(std::any_of(manager.getEnemies().begin(),manager.getEnemies().end(),
                              [](const auto& u) { return u->carriesUpgrade(); }));
            auto& enemies = manager.getEnemies();
            int counts[3]{};
            int previous = 0;
            for (auto& enemy : enemies) {
                const int type = dynamic_cast<EnemyMedium*>(enemy.get()) ? 0 :
                                 dynamic_cast<EnemyEasy*>(enemy.get()) ? 1 : 2;
                if (type == 2) CHECK(dynamic_cast<EnemyHard*>(enemy.get()));
                CHECK(type >= previous);
                previous = type;
                ++counts[type];
                constexpr int hp[]{30, 25, 38};
                CHECK(enemy->getHealth() == hp[type] + (n % 3 == 0 ? n * 6 / 5 : 0));
                CHECK(enemy->getSpeed() == 160.f);
                enemy->setAlive(false);
            }
            CHECK(counts[0] >= n + 1 && counts[0] <= n + 2);
            CHECK(counts[1] >= n + 2 && counts[1] <= n + 3);
            CHECK(counts[2] >= n && counts[2] <= n + 2);
            manager.update(0.f);
            CHECK(!manager.getWaveExists() && enemies.empty());
        }
        auto& fresh = start();
        auto& path = *fresh.waveManager;
        path.startNewWave();
        fresh.player->apply({upgrades::Capacity,2});
        fresh.player->apply({upgrades::Capacity,2});
        const int count = static_cast<int>(path.getEnemies().size());
        for (int frame = 0; frame < 3600 && path.getWaveExists(); ++frame)
            path.update(1.f / 60.f);
        CHECK(!path.getWaveExists());
        CHECK(fresh.player->getHealth() == fresh.player->getMaxHP() - count);
        CHECK(path.secondsUntilWave() == 30);
        path.update(15.f);
        fresh.gameplayUI->update(fresh.towers);
        CHECK(fresh.gameplayUI->timeFill.getScale().x == 0.5f);
        const auto track = fresh.gameplayUI->timeTrack.getGlobalBounds();
        CHECK(track.left + track.width/2 == static_cast<float>(game.window.getSize().x)/2);
        CHECK(fresh.gameplayUI->countdown.getPosition().x == track.left + track.width/2);
        fresh.gameplayUI->mouseLeftPressed = true;
        fresh.gameplayUI->mouseRightPressed = true;
        fresh.gameplayUI->pollInput(false);
        CHECK(!fresh.gameplayUI->turretSelected() && !fresh.gameplayUI->RightMouseClick());
        CHECK(fresh.gameplayUI->cursorPosition().x < 0);
        path.update(14.5f);
        fresh.gameplayUI->update(fresh.towers);
        CHECK(fresh.gameplayUI->displayedSeconds == 1 && !path.getWaveExists());
        path.update(0.5f);
        CHECK(path.getWaveNumber() == 2 && path.getWaveExists() && path.secondsUntilWave() == 0);
        for (auto& unit : path.getEnemies()) unit->setAlive(false);
        path.update(0.f);
        path.update(10.f);
        CHECK(path.secondsUntilWave() == 20);
        path.startNewWave();
        CHECK(path.getWaveNumber() == 3 && path.secondsUntilWave() == 0);
    }

    void purchases(GameState& play) {
        auto& ui = *play.gameplayUI;
        auto& towers = play.towers;
        auto click = [&](sf::Vector2f pos) {
            ui.mousePos = pos;
            ui.mouseLeftPressedLastFrame = true;
            ui.mouseLeftPressed = false;
            ui.update(towers);
        };
        constexpr int prices[]{50, 125, 225};
        for (std::size_t i = 0; i < 3; ++i) {
            auto icon = ui.menuTowers[i].getPosition() + sf::Vector2f(5, 5);
            int balance = play.player->getCoins();
            click(icon);
            CHECK(ui.selection == i && play.player->getCoins() == balance - prices[i]);
            click(play.map->waypoints()[1]); // Path
            CHECK(towers.size() == i && ui.preview.getTexture());
            ui.cancelPurchase();
            ui.cancelPurchase();
            CHECK(!ui.selection && play.player->getCoins() == balance);
            click(icon);
            if (i) {
                click({55, 55}); // Occupied
                CHECK(towers.size() == i && ui.selection);
            }
            click({55.f + 96.f * static_cast<float>(i), 55});
            CHECK(towers.size() == i + 1 && !ui.selection && !ui.preview.getTexture());
            CHECK(towers.back()->getTowerCost() == prices[i]);
        }
        click(ui.menuTowers[2].getPosition() + sf::Vector2f(5, 5));
        CHECK(!ui.selection && play.player->getCoins() == 100);
    }

    void combat() {
        auto& play = start();
        purchases(play);
        auto& manager = *play.waveManager;
        manager.startNewWave();
        auto& enemies = manager.getEnemies();
        CHECK(enemies.size() >= 2);
        auto& first = *enemies.front();
        auto* second = enemies[1].get();
        sf::RenderTexture overlay;
        CHECK(overlay.create(160,160));
        sf::Vector2f hover(65,65);
        first.setPosition(hover);
        first.setHealth(15);
        overlay.clear(sf::Color::Transparent);
        first.drawHealthOnHover(overlay, {0,0});
        overlay.display();
        CHECK(overlay.getTexture().copyToImage().getPixel(70,58).a == 0);
        first.drawHealthOnHover(overlay, {80,80});
        overlay.display();
        const auto image = overlay.getTexture().copyToImage();
        CHECK(image.getPixel(70,58).g > 100 && image.getPixel(105,58).g < 100);
        first.setHealth(30);
        sf::Vector2f queued(-500,0);
        for (auto& enemy : enemies) enemy->setPosition(queued);
        constexpr int ranges[]{120, 135, 180}, damage[]{3, 4, 6}, intervals[]{600, 500, 200};
        for (std::size_t i = 0; i < 3; ++i) {
            auto& tower = *play.towers[i];
            tower.handleMouseInteraction(tower.position + sf::Vector2f(5,5));
            CHECK(tower.showRange);
            tower.handleMouseInteraction(tower.position + sf::Vector2f(5,5));
            CHECK(tower.showRange);
            tower.handleMouseInteraction({0,0});
            CHECK(!tower.showRange);
            auto pos = tower.position + sf::Vector2f(static_cast<float>(ranges[i]) + 1.f, 0);
            first.setPosition(pos);
            CHECK(!tower.detectEnemies());
            pos.x -= 1;
            first.setPosition(pos);
            auto nearer = pos - sf::Vector2f(10, 0);
            second->setPosition(nearer);
            CHECK(tower.detectEnemies() == &first);
            sf::Vector2f outside(-200, 96);
            second->setPosition(outside);
            CHECK(tower.fireInterval.asMilliseconds() == intervals[i]);
            tower.fireInterval = sf::Time::Zero;
            int hp = first.getHealth();
            tower.update(0.02f);
            CHECK(tower.projectile && first.getHealth() == hp);
            pos = tower.projectile->getPosition();
            first.setPosition(pos);
            tower.update(0.01f);
            CHECK(!tower.projectile && first.getHealth() == hp - damage[i]);
            tower.fire(first);
            tower.updateProjectile(5.f);
            CHECK(!tower.projectile);
        }
        CHECK(play.player->getScore() == 0 && play.player->getCoins() == 100);
        auto& tower = *play.towers.back();
        first.setHealth(1);
        tower.fire(first);
        auto hit = tower.projectile->getPosition();
        first.setPosition(hit);
        tower.checkCollisions();
        CHECK(!first.getAlive() && play.player->getScore() == 75 && play.player->getCoins() == 109);
        manager.update(0.f);
        CHECK(!enemies.empty() && enemies.front().get() == second);
    }

    void scores() {
        // Assets are already loaded. Only enter a newly created directory.
        const auto base = fs::current_path();
        const auto scratch = base / ("scores-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        CHECK(fs::create_directory(scratch));
        fs::current_path(scratch);
        game.applyTransition({Screen::HighScores});
        CHECK(dynamic_cast<HighScoresState&>(*game.activeState).highScores.empty());
        std::ofstream("HighsSores.txt") << "Old 10 2 3\nbroken 1\n";
        game.applyTransition({Screen::GameOver, 500, 1, 25});
        auto& over = dynamic_cast<GameOverState&>(*game.activeState);
        CHECK(over.isValidPlayerName("Test99") && !over.isValidPlayerName("bad name"));
        over.savePlayerScore("Test99");
        game.applyTransition({Screen::HighScores});
        auto& list = dynamic_cast<HighScoresState&>(*game.activeState);
        CHECK(list.highScores.size() == 2 && list.rows.size() == 2);
        CHECK(list.highScores[0] == std::make_tuple("Test99", 500, 1, 25));
        CHECK(list.highScores[1] == std::make_tuple("Old", 10, 2, 3));
        fs::current_path(base);
        fs::remove(scratch / "HighsSores.txt");
        fs::remove(scratch);
    }

    void upgradesTest() {
        using namespace upgrades;
        std::mt19937 rng(23);
        std::array<int,3> rolls{};
        for (int i = 0; i < 10000; ++i) {
            auto cards = draw(rng,[](Kind) { return true; });
            CHECK(cards.size() == 3);
            CHECK(cards[0].kind != cards[1].kind && cards[1].kind != cards[2].kind && cards[0].kind != cards[2].kind);
            for (auto c : cards) ++rolls[c.rarity];
        }
        for (std::size_t i = 0; i < rolls.size(); ++i)
            CHECK(std::abs(rolls[i] - weights[i]*300) < 600);
        std::cout << "Rarity counts: " << rolls[0] << " " << rolls[1] << " " << rolls[2] << std::endl;
        auto& play = start();
        auto& p = *play.player;
        auto& w = *play.waveManager;
        auto& ui = *play.gameplayUI;
        auto capture = [&](const std::string& name) {
            if (!std::getenv("TD_GUI_CAPTURE")) return;
            sf::RenderTexture target;
            CHECK(target.create(1296,720));
            play.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile(name+".png"));
        };
        CHECK(p.getMaxHP() == 5 && p.getHealth() == 5 && !p.canApply(Heal));
        p.decreaseHealth(2);
        CHECK(p.apply({Capacity,1}) && p.getMaxHP() == 7 && p.getHealth() == 5);
        CHECK(p.apply({Heal,2}) && p.getHealth() == 7);
        purchases(play);
        for (auto& t : play.towers) {
            const float radius = t->radius(), interval = t->interval();
            int hit = t->hitHundredths();
            CHECK(t->apply({Damage,0}) && t->apply({Damage,1}));
            CHECK(t->hitHundredths() == hit*108/100);
            CHECK(t->apply({Range,2}) && std::abs(t->radius()-radius*1.15f) < 0.001f);
            CHECK(t->rangeCoverage.getRadius() == t->radius());
            CHECK(t->apply({Speed,2}) && t->interval() < interval);
            CHECK(!t->apply({Heal,1}));
        }
        CHECK(p.apply({Discount,2}) && p.price(50) == 45);
        CHECK(p.apply({Income,1}));
        ui.update(play.towers);
        CHECK(ui.prices[0] == 45 && ui.turretCostText[0].getString() == "45");
        CHECK(ui.healthSprites.size() == 7);
        w.startNewWave();
        auto& units = w.getEnemies();
        CHECK(std::any_of(units.begin(),units.end(),[](auto& u){return u->carriesUpgrade();}));
        for (auto& unit : units) unit->setCarrier(false);
        auto& tower = *play.towers.front();
        for (int i = 0; i < 10; ++i) CHECK(tower.apply({Critical,2}));
        CHECK(!tower.apply({Critical,0}) && w.critical(100) && !w.critical(0));
        CHECK(tower.apply({Bounty,2}));
        for (int i = 0; i < 2; ++i) {
            auto& u = *units[i];
            u.setCarrier(true);
            u.setHealth(6);
            tower.fire(u);
            auto hit = tower.projectile->getPosition();
            u.setPosition(hit);
            tower.checkCollisions();
            CHECK(!u.getAlive());
        }
        CHECK(p.getCoins() == 121);
        w.update(0);
        CHECK(!w.choices() && w.getWaveExists());
        units.front()->setCarrier(true);
        units.front()->update(100);
        for (auto& u : units) u->setAlive(false);
        play.setInputEnabled(false);
        play.update(0);
        CHECK(w.choices() == 2 && p.getCoins() == 143);
        CHECK(play.draft->cards().size() == 3);
        capture("upgrade-cards");
        auto click = [&](int x, int y) {
            sf::Event e{};
            e.type = sf::Event::MouseButtonPressed;
            e.mouseButton = {sf::Mouse::Left,x,y};
            play.handleInput(e);
        };
        while (w.choices()) {
            int before = w.choices();
            w.startNewWave();
            play.update(120.f);
            CHECK(w.getWaveNumber() == 1 && w.secondsUntilWave() == 0);
            auto card = play.draft->cards().front();
            click(260,300);
            if (card.local()) {
                CHECK(play.draft->selected());
                capture("upgrade-target");
                click(800,450);
                CHECK(w.choices() == before && w.secondsUntilWave() == 0);
                auto& chosen = *play.towers[1];
                int old = chosen.local()[card.kind];
                click(160,70);
                CHECK(chosen.local()[card.kind] > old);
            }
            CHECK(w.choices() == before-1);
        }
        CHECK(w.secondsUntilWave() == 30 && !play.draft->active());
        play.mousePos = {160,70};
        capture("upgrade-stats");
        while (p.apply({Capacity,2})) {}
        while (p.apply({Discount,2})) {}
        CHECK(p.getMaxHP() == hpLimit && p.price(50) == minimumPrice);
        p.decreaseHealth(3);
        ui.update(play.towers);
        CHECK(ui.healthSprites.size() == hpLimit);
        for (const auto& heart : ui.healthSprites) {
            auto b = heart.getGlobalBounds();
            CHECK(b.left+b.width < 320 && b.top+b.height < 720);
        }
        CHECK(ui.healthSprites.back().getTexture() == &game.textureManager.getTexture("HPnull"));
        play.showGlobals = true;
        capture("upgrade-globals");
        auto& fresh = start();
        CHECK(fresh.player->getMaxHP() == initialHP && fresh.player->getHealth() == initialHP);
        CHECK(fresh.player->price(50) == 50 && fresh.waveManager->choices() == 0);
    }

    void gui() {
        sf::RenderTexture target;
        auto capture = [&](const std::string& name) {
            target.clear();
            game.activeState->render(&target);
            target.display();
            if (std::getenv("TD_GUI_CAPTURE"))
                CHECK(target.getTexture().copyToImage().saveToFile(name+".png"));
        };
        for (auto size : {sf::Vector2u(1024,768), sf::Vector2u(1920,1080), sf::Vector2u(1296,720)}) {
            CHECK(target.create(size.x,size.y));
            Game::fitView(target);
            game.applyTransition({Screen::Gameplay});
            auto& play = dynamic_cast<GameState&>(*game.activeState);
            for (auto* control : {&play.difficulty,&play.reroll,&play.startButton,&play.back}) {
                CHECK(!control->isPressed());
            }
            const auto mapped = [&](sf::Vector2f p) {
                return target.mapPixelToCoords(target.mapCoordsToPixel(p));
            };
            CHECK(play.difficulty.contains(mapped({150,600})));
            CHECK(play.reroll.contains(mapped({700,600})));
            CHECK(play.startButton.contains(mapped({1090,600})));
            CHECK(play.back.contains(mapped({1100,670})));
            CHECK(!play.startButton.contains(mapped({1100,670})));
            capture("preview-"+std::to_string(size.x));
            play.reroll.update(mapped({700,600}),false);
            CHECK(play.reroll.isHovered());
            play.reroll.update(mapped({700,600}),true);
            CHECK(play.reroll.isPressed());
            play.startButton.setEnabled(false);
            CHECK(!play.startButton.contains(mapped({1090,600})));
            sf::Event back{};
            back.type = sf::Event::MouseButtonPressed;
            back.mouseButton = {sf::Mouse::Left,1100,670};
            play.handleInput(back);
            CHECK(play.transition().screen == Screen::Menu);
            game.applyTransition(play.transition());
        }
        capture("main-menu");
        const auto choose = [&](float y, Screen expected) {
            game.applyTransition({Screen::Menu});
            auto& menu = dynamic_cast<MainMenu&>(*game.activeState);
            for (auto& [key,control] : menu.button) control->update({1010,y},true);
            menu.updateButtons();
            CHECK(menu.transition().screen == expected);
        };
        choose(430,Screen::Gameplay);
        choose(550,Screen::HighScores);
        choose(610,Screen::Exit);
        choose(490,Screen::Options);
        game.applyTransition(game.activeState->transition());
        auto& options = dynamic_cast<OptionsState&>(*game.activeState);
        CHECK(options.volumeDownButton->contains({388,240}));
        CHECK(options.volumeUpButton->contains({465,240}));
        CHECK(options.returnButton->contains({1100,625}));
        capture("options");
        game.applyTransition({Screen::HighScores});
        CHECK(dynamic_cast<HighScoresState&>(*game.activeState).returnButton->contains({1100,625}));
        capture("leaderboard");
        game.applyTransition({Screen::GameOver, 100, 2, 30});
        CHECK(dynamic_cast<GameOverState&>(*game.activeState).quitButton->contains({650,550}));
        capture("game-over");
        CHECK(start().returnButton->contains({24,24}));
        capture("hud");
    }

    void lifecycle() {
        for (int i = 0; i < 3; ++i) {
            auto& play = start();
            CHECK(play.player->getHealth() == upgrades::initialHP && play.towers.empty());
            play.waveManager->startNewWave();
            game.render();
            CHECK(!play.checkForDefeat(1));
            play.player->decreaseHealth(10);
            CHECK(!play.checkForDefeat(1));
            CHECK(play.checkForDefeat(2));
            CHECK(play.checkForDefeat(65));
            CHECK(!play.checkForDefeat(65));
            game.applyTransition({Screen::Menu});
            CHECK(dynamic_cast<MainMenu*>(game.activeState.get()));
        }
        auto& play = start();
        play.player->increaseScore(2137);
        play.player->decreaseHealth(10);
        sf::sleep(sf::milliseconds(1050));
        game.update();
        CHECK(dynamic_cast<GameOverState&>(*game.activeState).score == 2137);
        start().waveManager->startNewWave();
        game.applyTransition({Screen::Exit});
        CHECK(!game.window.isOpen());
    }
};

int main(int argc, char** argv) try {
    CHECK(argc == 2);
    const std::string_view scenario(argv[1]);
    if (scenario == "player") {
        testPlayer();
        return 0;
    }
    GameTests tests;
    if (scenario == "upgrades") tests.upgradesTest();
    else if (scenario == "gui") tests.gui();
    else if (scenario == "routes") tests.routes();
    else if (scenario == "waves") tests.waves();
    else if (scenario == "combat") tests.combat();
    else if (scenario == "scores") tests.scores();
    else if (scenario == "lifecycle") tests.lifecycle();
    else throw std::invalid_argument("Unknown scenario");
    return 0;
} catch (const std::exception& error) {
    std::cerr << "GameTests.cpp " << error.what() << '\n';
    return 1;
}
