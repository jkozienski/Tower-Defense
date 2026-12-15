#include "core/Game.h"
#include "states/GameState.h"
#include "states/GameOverState.h"
#include "states/HighScoreState.h"
#include "states/MainMenu.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyHard.h"

#include <chrono>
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
        return dynamic_cast<GameState&>(*game.activeState);
    }

    void waves() {
        auto& play = start();
        auto& manager = *play.waveManager;
        CHECK(play.map->getPathDistance() == 32);
        for (int n = 1; n <= 100; ++n) {
            manager.startNewWave();
            manager.startNewWave();
            CHECK(manager.getWaveNumber() == n);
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
                CHECK(enemy->getSpeed() == 0.08f);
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
        const int count = static_cast<int>(path.getEnemies().size());
        for (int frame = 0; frame < 3600 && path.getWaveExists(); ++frame)
            path.update(1.f / 60.f);
        CHECK(!path.getWaveExists());
        CHECK(fresh.player->getHealth() == 10 - count);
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
            click({60, 100}); // Path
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
        constexpr int ranges[]{120, 135, 180}, damage[]{3, 4, 6}, intervals[]{600, 500, 200};
        for (std::size_t i = 0; i < 3; ++i) {
            auto& tower = *play.towers[i];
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

    void lifecycle() {
        for (int i = 0; i < 3; ++i) {
            auto& play = start();
            CHECK(play.player->getHealth() == 10 && play.towers.empty());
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
    if (scenario == "waves") tests.waves();
    else if (scenario == "combat") tests.combat();
    else if (scenario == "scores") tests.scores();
    else if (scenario == "lifecycle") tests.lifecycle();
    else throw std::invalid_argument("Unknown scenario");
    return 0;
} catch (const std::exception& error) {
    std::cerr << "GameTests.cpp " << error.what() << '\n';
    return 1;
}
