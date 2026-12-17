#include "resources/SpriteBatch.h"
#include "core/Game.h"
#include "ui/DesignSystem.h"
#include "states/GameState.h"
#include "states/GameOverState.h"
#include "states/HighScoreState.h"
#include "states/MainMenu.h"
#include "states/OptionsState.h"
#include "entities/enemies/EnemyMedium.h"
#include "entities/enemies/EnemyEasy.h"
#include "entities/enemies/EnemyHard.h"

#include <chrono>
#include <cstring>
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

void testAtlas() {
    TextureManager assets;
    const auto& world = assets.getWorldAtlas();
    CHECK(&world == &assets.getWorldAtlas());
    CHECK(world.towers.at("archer").anchor == sf::Vector2i(383,310));
    CHECK(world.terrain.at("roadA10").rect == sf::IntRect(256,256,128,128));
    CHECK(world.structures.at("gate_S").anchor == sf::Vector2i(211,302));
    auto first = world.towers.sprite("archer");
    first.setRotation(90);
    CHECK(world.towers.sprite("archer").getRotation() == 0);

    // Compare the same translucent layers with and without batching, including
    // an untextured interleave, a texture change and a final implicit flush.
    {
        sf::RenderTexture canvas;
        CHECK(canvas.create(160,160));
        auto body = world.undead.sprite("fallen_knight_west_walk_0");
        body.setPosition(78,108);
        auto second = body;
        second.move(18,-7);
        second.setColor({172,225,182,155});
        auto ice = world.traps.sprite("freeze");
        ice.setScale(.25f,.25f);
        ice.setPosition(80,90);
        sf::RectangleShape stripe({120,10});
        stripe.setPosition(20,82);
        stripe.setFillColor({255,0,0,130});
        auto paint = [&](auto& out) {
            out.draw(body);
            out.draw(second);
            out.draw(stripe);
            out.draw(ice);
            out.draw(second);
        };
        canvas.clear(sf::Color::Transparent);
        paint(canvas);
        canvas.display();
        const auto reference = canvas.getTexture().copyToImage();
        canvas.clear(sf::Color::Transparent);
        sf::VertexArray storage;
        {
            SpriteBatch batch(canvas,storage);
            paint(batch);
            CHECK(storage.getVertexCount()==4);
        }
        CHECK(storage.getVertexCount()==0);
        canvas.display();
        const auto actual = canvas.getTexture().copyToImage();
        CHECK(std::memcmp(actual.getPixelsPtr(),reference.getPixelsPtr(),160*160*4)==0);
    }

    // Reassemble every source PNG with the GPU, including the transparent gutters.
    sf::RenderTexture target;
    CHECK(target.create(1536,1024));
    const auto verify = [&](const SpriteAtlas& atlas, const char* file, std::size_t count) {
        CHECK(atlas.entries().size() == count);
        CHECK(!atlas.texture().isSmooth() && !atlas.texture().isRepeated());
        sf::Image expected;
        CHECK(expected.loadFromFile(std::string("assets/textures/world/") + file));
        CHECK(expected.getSize() == target.getSize());
        CHECK(atlas.texture().getSize() == target.getSize());
        target.clear(sf::Color::Transparent);
        for (const auto& [name, region] : atlas.entries()) {
            auto sprite = atlas.sprite(name);
            CHECK(sprite.getTexture() == &atlas.texture());
            CHECK(sprite.getOrigin() == sf::Vector2f(region.anchor));
            const auto& r = region.rect;
            sprite.setPosition(sf::Vector2f(sf::Vector2i(r.left, r.top) + region.anchor));
            target.draw(sprite, sf::BlendNone);
        }
        target.display();
        const auto actual = target.getTexture().copyToImage();
        CHECK(std::memcmp(actual.getPixelsPtr(), expected.getPixelsPtr(), target.getSize().x * target.getSize().y * 4) == 0);
    };
    verify(world.towers, "world_01_towers.png", 15);
    CHECK(world.undead.entries().size()==576);
    CHECK(world.undead.sprite("bone_runner_east_idle_0").getTextureRect()==world.runner[0].rect);
    CHECK(world.undead.sprite("skeleton_warrior_south_idle_0").getTextureRect()==world.warrior[1].rect);
    CHECK(world.undead.sprite("fallen_knight_north_idle_0").getTextureRect()==world.knight[3].rect);
    verify(world.traps, "world_02_traps.png", 16);
    verify(world.terrain, "world_03_terrain_tileset.png", 96);
    verify(world.vegetation, "world_04_vegetation.png", 24);
    verify(world.environment, "world_05_environment.png", 24);
    verify(world.structures, "world_06_spawn_and_base.png", 14);
    CHECK(target.create(1536,1152));
    verify(world.undead, "world_07_enemies_undead.png", 576);

    try {
        world.towers.at("gate_S");
        CHECK(false);
    } catch (const std::out_of_range&) {}

    const auto reject = [](const std::string& rows, std::string_view reason) {
        std::istringstream input("sheet,name,x,y,width,height,anchorX,anchorY\r\n" + rows);
        try {
            WorldAtlas invalid(input);
        } catch (const std::runtime_error& e) {
            CHECK(std::string_view(e.what()).find(reason) != std::string_view::npos);
            return;
        }
        CHECK(false);
    };
    reject("1,a,0,0,1,1,0,0\n1,a,1,1,1,1,0,0", "world.csv:3: Duplicate");
    reject("1,a,1535,0,2,1,0,0", "Invalid atlas region");
    reject("1,a,0,0,8,8,8,0", "Anchor outside");
    reject("0,a,0,0,1,1,0,0", "Unknown sheet");
    reject("1,a,0,0,1,1,0,0x", "Invalid integer");
    reject("1,a,0,0,1", "Expected eight fields");
    reject("1,a,0,0,1,1,0,0", "missing sheet 2");
}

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
    Game game{std::filesystem::path{}};

    // Keep the logical resolution last for subsequent input checks.
    inline static const sf::Vector2u screenSizes[]{{1024,768},{1920,1080},{2560,1440},{1296,720}};

    void captureScreenSizes(const std::string& tag) {
        if (!std::getenv("TD_GUI_CAPTURE")) return;
        for (auto size : screenSizes) {
            if (size.x>sf::Texture::getMaximumSize()) continue;
            sf::RenderTexture target;
            CHECK(target.create(size.x,size.y));
            Display::fitView(target);
            target.clear();
            game.activeState->render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile(tag+"-"+std::to_string(size.x)+".png"));
        }
    }

    GameState& start() {
        game.applyTransition({Screen::Gameplay});
        auto& play = dynamic_cast<GameState&>(*game.activeState);
        play.begin();
        return play;
    }

    void simulate(bool maxed = false, bool extended = false) {
        if (maxed) {
            for (std::size_t i=0;i<meta::powers.size();++i)
                game.progression.levels.values[i]=meta::powers[i].limit;
        }
        for (int level = 0; level < 3; ++level) {
            for (int strategy = extended ? 3 : 0; strategy < (extended ? 6 : 5); ++strategy) {
                int cleared = 0, first = 0, fifth = 0, tenth = 0, last = 0, final = 0;
                const unsigned samples = extended ? 3u : 12u;
                double exposure = 0;
                for (unsigned seed = 0; seed < samples; ++seed) {
                    GameState play(&game.window,&game.textureManager,&game.soundManager,game.progression);
                    play.level = static_cast<Difficulty>(level);
                    play.regenerate(MapGenerationConfig::preset(play.level,seed));
                    CHECK(!play.fromFile);
                    play.begin();
                    auto& w = *play.waveManager;
                    auto& p = *play.player;
                    auto& ui = *play.gameplayUI;
                    w.rng.seed(1000+seed);
                    play.draft->rng.seed(2000+seed);
                    for (int wave = 1; wave <= (extended ? 40 : 20); ++wave) {
                        ui.updateCoinAmount();
                        // Buy at the unoccupied cell covering the most path centers.
                        for (;;) {
                            const auto id = strategy >= 3 ? play.towers.size()%3 : static_cast<std::size_t>(strategy);
                            if (ui.prices[id] > p.getCoins()) break;
                            auto tower = ui.createTower(id);
                            tower->soundManager = nullptr;
                            int best = 0;
                            sf::Vector2f spot;
                            for (int y = 1; y <= 9; ++y) for (int x = 1; x <= 25; ++x) {
                                if (play.map->getGrid()[y][x] != '.') continue;
                                sf::Vector2f pos(static_cast<float>(x*48),static_cast<float>(y*48));
                                if (std::any_of(play.towers.begin(),play.towers.end(),
                                    [&](auto& t){ return t->position == pos; })) continue;
                                int hits = 0;
                                for (auto pt : play.map->waypoints()) {
                                    auto d = pt-pos-sf::Vector2f(24,24);
                                    hits += d.x*d.x+d.y*d.y <= tower->radius()*tower->radius();
                                }
                                // Strategy 5 takes the first legal cell with any coverage.
                                if (hits > best && (strategy!=5 || best==0)) { best = hits; spot = pos; }
                            }
                            if (!best) break;
                            if (play.towers.empty()) {
                                // Measure the first creep's time in range on the actual polyline.
                                auto& points = play.map->waypoints();
                                for (std::size_t j = 1; j < points.size(); ++j) {
                                    for (int pixel = 0; pixel < 48; ++pixel) {
                                        auto pos = points[j-1]+(points[j]-points[j-1])*(static_cast<float>(pixel)/48);
                                        auto d = pos-spot-sf::Vector2f(24,24);
                                        if (d.x*d.x+d.y*d.y <= tower->radius()*tower->radius())
                                            exposure += 1.0/balance::profile(play.level).speed;
                                    }
                                }
                            }
                            tower->setPosition(spot.x,spot.y);
                            p.decreaseCoins(ui.prices[id]);
                            play.towers.push_back(std::move(tower));
                        }
                        w.startNewWave();
                        constexpr float tick = static_cast<float>(balance::tick);
                        int steps = 0;
                        while (w.getWaveExists() && p.getHealth()) {
                            CHECK(++steps < 120*90);
                            w.update(tick);
                            for (auto& t : play.towers) t->update(tick);
                        }
                        if (!p.getHealth()) break;
                        ++cleared;
                        first += wave == 1;
                        fifth += wave == 5;
                        tenth += wave == 10;
                        last += wave == 15;
                        final += wave == 20;
                        if (strategy == 4) while (w.choices()) w.resolveChoice();
                        play.draft->prepare();
                        while (play.draft->active()) {
                            CHECK(play.draft->choose(0));
                            if (play.draft->selected()) {
                                for (auto& t : play.towers) if (play.draft->assign(*t)) break;
                                CHECK(!play.draft->selected());
                            }
                        }
                        for (auto& t : play.towers) t->update(30.f);
                    }
                }
                std::cout << level << " " << strategy << " | " << first << " " << fifth << " " << tenth << " " << last << " " << final
                          << " avg " << static_cast<double>(cleared)/samples << " exposure " << exposure/samples << std::endl;
            }
        }
    }

    void terrain() {
        sf::RenderTexture target;
        const auto render = [&](const Map& map) {
            target.clear(sf::Color::Transparent);
            map.render(&target);
            target.display();
            return target.getTexture().copyToImage();
        };

        // A tight hairpin must keep both extreme lanes inside the stone strip.
        std::istringstream input("XTT..\n..T..\n.TT..\n.T...\n.TTTE\n");
        const auto route = MapGenerator::read(input);
        CHECK(target.create(240,240));
        const Map bend(route,48,48,&game.textureManager);
        const auto actual=render(bend);
        CHECK(bend.roadPosition(0)==bend.waypoints().front());
        CHECK(bend.roadPosition(480)==bend.waypoints().back());
        for (int d=1;d<480;++d) {
            for (float lane : {-10.f,0.f,10.f}) {
                const auto point=bend.roadPosition(d,lane);
                const auto pixel=actual.getPixel(unsigned(point.x),unsigned(point.y));
                CHECK(pixel.r>pixel.g);
            }
        }

        // The frame must clip only the drawing, including partially visible edge cells.
        CHECK(target.create(1296,720));
        game.applyTransition({Screen::Gameplay});
        auto& play = dynamic_cast<GameState&>(*game.activeState);
        const auto config = MapGenerationConfig::preset(Difficulty::Medium,43);
        const auto generated = MapGenerator::generate(config);
        CHECK(generated);
        const Map full(*generated,48,48,&game.textureManager);
        const auto reference = render(full);
        play.regenerate(config);
        CHECK(!play.fromFile && play.map);
        CHECK(play.map->getGrid() == generated->grid);
        CHECK(play.map->waypoints() == full.waypoints());
        CHECK(play.map->cumulativeDistances() == full.cumulativeDistances());
        const auto clipped = render(*play.map);
        for (unsigned y = 0; y < 720; ++y) {
            for (unsigned x = 0; x < 1296; ++x) {
                if (x >= 39 && x < 1257 && y >= 39 && y < 518) {
                    CHECK(clipped.getPixel(x,y).a == 255);
                    CHECK(clipped.getPixel(x,y) == reference.getPixel(x,y));
                } else CHECK(clipped.getPixel(x,y).a == 0);
            }
        }
        const auto scenery = [&] {
            target.clear(sf::Color::Transparent);
            play.drawDecorations(target);
            target.display();
            return target.getTexture().copyToImage();
        };
        CHECK(!play.decorations.empty());
        const auto first = scenery();
        play.regenerate(config);
        const auto repeat = scenery();
        CHECK(std::memcmp(first.getPixelsPtr(),repeat.getPixelsPtr(),1296*720*4) == 0);
        for (const auto& item : play.decorations) {
            CHECK(play.map->getTile(item.cell.x/48,item.cell.y/48) == '.');
            const auto bounds = item.sprite.getGlobalBounds();
            CHECK(bounds.left >= item.cell.x-.001f && bounds.top >= item.cell.y-.001f);
            CHECK(bounds.left+bounds.width <= item.cell.x+48.001f);
            CHECK(bounds.top+bounds.height <= item.cell.y+48.001f);
        }
        play.begin();
        const auto cell = play.decorations.front().cell;
        auto tower = play.gameplayUI->createTower(0);
        tower->setPosition(cell.x,cell.y);
        play.towers.push_back(std::move(tower));
        const auto occupied = scenery();
        CHECK(std::memcmp(first.getPixelsPtr(),occupied.getPixelsPtr(),1296*720*4) != 0);
        for (unsigned y = unsigned(cell.y); y < unsigned(cell.y)+48; ++y)
            for (unsigned x = unsigned(cell.x); x < unsigned(cell.x)+48; ++x)
                CHECK(occupied.getPixel(x,y).a == 0);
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
            const auto pixel = game.window.mapCoordsToPixel(sf::Vector2f(sf::Vector2i(x,610)));
            e.mouseButton = {sf::Mouse::Left,pixel.x,pixel.y};
            play.handleInput(e);
        };
        auto config = MapGenerationConfig::preset(Difficulty::Medium,42);
        config.attempts = 0;
        play.regenerate(config,"assets/maps/missing.txt");
        click(1000);
        CHECK(play.preview && !play.map && !play.waveManager);
        game.render();
        play.regenerate(config);
        CHECK(play.fromFile && play.map->getPathDistance() == 32);
        const auto checkStructures = [&] {
            const auto& atlas = game.textureManager.getWorldAtlas().structures;
            const auto& route = play.map->waypoints();
            CHECK(play.cave.getTextureRect() == atlas.at("cave_E").rect);
            CHECK(play.gate.getTextureRect() == atlas.at("gate_W").rect);
            CHECK(play.cave.getGlobalBounds().contains(39.f,route.front().y));
            CHECK(play.gate.getGlobalBounds().contains(1256.f,route.back().y));
            CHECK(route.front().x == 24.f && route.back().x == 1320.f);
            for (const auto* sprite : {&play.cave,&play.gate}) {
                const auto bounds = sprite->getGlobalBounds();
                CHECK(bounds.left >= 0 && bounds.left+bounds.width <= 1296);
                CHECK(bounds.top >= 39 && bounds.top+bounds.height <= 518);
            }
        };
        checkStructures();
        click(700);
        CHECK(play.seed == 43 && !play.fromFile && play.level == Difficulty::Medium);
        checkStructures();
        click(450);
        CHECK(play.level == Difficulty::Hard && play.preview && !play.gameplayUI);
        CHECK(play.seed == 43);
        click(450);
        CHECK(play.level == Difficulty::Easy && play.seed == 43);
        click(450);
        CHECK(play.level == Difficulty::Medium && play.seed == 43);
        click(450);
        CHECK(play.level == Difficulty::Hard && play.seed == 43);
        checkStructures();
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
        click(450);
        CHECK(!play.preview && play.map.get() == map && play.seed == 43 && play.level == Difficulty::Hard);
        auto& ui = *play.gameplayUI;
        ui.mousePos = {ui.waveButton.left+5,ui.waveButton.top+5};
        ui.mouseLeftPressedLastFrame = ui.mouseLeftPressed;
        ui.mouseLeftPressed = true;
        ui.checkWaveButton();
        play.waveManager->update(120.f);
        CHECK(play.waveManager->getWaveNumber() == 0 && play.waveManager->getEnemies().empty());
        purchases(play);
        CHECK(!play.waveManager->getWaveExists());
        ui.mousePos = {ui.waveButton.left+5,ui.waveButton.top+5};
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
        CHECK(enemy.getFinished() && enemy.getPathProgress() == 1 && play.player->getHealth() == 7);
    }

    void enemyRotation() {
        std::istringstream input("..TTTTT\n..T...T\nXTT...T\n......T\n....TTT\n....T..\n....TTE\n");
        Map route(MapGenerator::read(input),48,48,&game.textureManager);
        Player owner(5,0,500);
        const sf::Vector2f pos(0,96), offset(24,24);
        auto verify = [&]<class Unit>() {
            for (int fps : {30,60,144,240}) {
                Unit unit(pos,25,100,1,96,5,50,&route,&game.textureManager,&owner);
                const auto initial = unit.getGlobalBounds();
                CHECK(unit.pose().getTextureRect()==unit.rows->front().rect);
                CHECK(unit.pose().getTexture()==&game.textureManager.getWorldAtlas().undead.texture());
                float last = unit.sprite.getRotation();
                CHECK(last == 0.f);
                // Half-second samples: straight, corner, straight, corner, ...
                const float expected[]{0,315,270,315,0,0,0,45,90,90,90,135,180,135,90,45,0};
                for (float angle : expected) {
                    for (int i = 0; i < fps/2; ++i) {
                        unit.update(1.f/static_cast<float>(fps));
                        const auto rotation = unit.sprite.getRotation();
                        CHECK(std::abs(std::remainder(rotation-last,360.f)) <= 541.f/static_cast<float>(fps));
                        last = rotation;
                        const auto center = unit.getPosition()+offset;
                        CHECK(unit.sprite.getPosition() == center);
                        const auto visual = unit.visualCenter();
                        CHECK(unit.pose().getPosition()==sf::Vector2f(std::round(visual.x),std::round(visual.y)+5));
                        const auto hit = unit.getGlobalBounds();
                        CHECK(hit.width == initial.width && hit.height == initial.height);
                        CHECK(std::abs(hit.left + hit.width/2 - center.x) < 0.001f);
                        CHECK(std::abs(hit.top + hit.height/2 - center.y) < 0.001f);
                    }
                    CHECK(std::abs(std::remainder(last-angle,360.f)) < 0.002f);
                    const auto body = unit.pose();
                    const auto rect = body.getTextureRect();
                    CHECK(body.getRotation()==0);
                    CHECK(rect.left/rect.width>=4 && rect.left/rect.width<10);
                    if (std::fmod(angle,90.f)==0)
                        CHECK(rect.top==(*unit.rows)[static_cast<unsigned>(angle/90.f)].rect.top);
                }
                CHECK(!unit.getFinished());
            }
            // Run both poses through the complete hairpin, including the exit tick.
            Player baseline(5,0,500), shifted(5,0,500);
            Unit a(pos,25,100,1,96,5,50,&route,&game.textureManager,&baseline);
            Unit b(pos,25,100,1,96,5,50,&route,&game.textureManager,&shifted);
            b.setLane(1);
            auto previous = b.visualCenter();
            for (int tick=0; tick<3000 && !a.getFinished(); ++tick) {
                a.update(1.f/120);
                b.update(1.f/120);
                CHECK(a.getFinished()==b.getFinished());
                CHECK(a.getGlobalBounds()==b.getGlobalBounds());
                CHECK(a.getPathProgress()==b.getPathProgress());
                const auto delta = b.visualCenter()-previous;
                CHECK(std::hypot(delta.x,delta.y)<1.7f);
                CHECK(std::abs(std::hypot(b.visualCenter().x-a.visualCenter().x,b.visualCenter().y-a.visualCenter().y)-b.lane)<.02f);
                previous = b.visualCenter();
            }
            CHECK(a.getFinished() && baseline.getHealth()==4 && shifted.getHealth()==4);
            Unit fast(pos,25,100,1,96,5,50,&route,&game.textureManager,&owner);
            fast.update(6.5f);
            CHECK(fast.sprite.getRotation() == 180.f);
            fast.update(0.f);
            CHECK(fast.sprite.getRotation() == 180.f);
        };
        verify.template operator()<EnemyEasy>();
        verify.template operator()<EnemyMedium>();
        verify.template operator()<EnemyHard>();
        CHECK(owner.getHealth() == 5);
    }

    void frameRates() {
        std::vector<int> reference;
        for (int fps : {30,60,120,144,165,240,500}) {
            game.applyTransition({Screen::Gameplay});
            auto& play = dynamic_cast<GameState&>(*game.activeState);
            play.regenerate(MapGenerationConfig::preset(play.level,42));
            play.begin();
            auto& w = *play.waveManager;
            w.rng.seed(99);
            auto t = play.gameplayUI->createTower(1);
            t->soundManager = nullptr;
            auto pos = play.map->waypoints()[2] + sf::Vector2f(-24,-72);
            t->setPosition(pos.x,pos.y);
            play.towers.push_back(std::move(t));
            w.startNewWave();
            for (int frame = 0; frame < 5*fps; ++frame) play.simulateFrame(1.0/fps);
            std::vector<int> result{play.player->getCoins(),play.player->getScore()};
            for (const auto& enemy : w.getEnemies()) {
                result.push_back(enemy->getHealth());
                result.push_back(static_cast<int>(enemy->getRemainingDistance()*100));
            }
            if (reference.empty()) reference = result;
            CHECK(result == reference);
        }
    }

    void progression() {
        {
            const auto directory = fs::temp_directory_path()/("td-profile-"+std::to_string(
                std::chrono::steady_clock::now().time_since_epoch().count()));
            CHECK(fs::create_directory(directory));
            const auto file = directory/"progression.dat";
            meta::Profile account(file);
            {
                meta::Run run(account,Difficulty::Medium);
                CHECK(run.complete(10)==4);
                CHECK(!account.buy(0) && !account.reset());
            }
            CHECK(meta::Profile(file).earned==4 && account.buy(0));
            meta::Profile restored(file);
            CHECK(restored.games==1 && restored.balance==3 && restored.levels.values[0]==1);
            CHECK(restored.reset() && meta::Profile(file).balance==4);
            CHECK(meta::Profile(file).spent==1 && meta::Profile(file).levels.invested()==0);
            CHECK(restored.reset() && restored.balance==4);
            CHECK(fs::create_directory(directory/"progression.dat.tmp"));
            CHECK(!restored.buy(0) && restored.balance==4 && meta::Profile(file).balance==4);
            fs::remove(directory/"progression.dat.tmp");
            std::ofstream(file) << "TDCP 42 future";
            meta::Profile future(file);
            CHECK(!future.writable() && !future.save() && fs::file_size(file)==14);
            std::ofstream(file) << "TDCP 1 -1";
            meta::Profile corrupt(file);
            CHECK(!corrupt.balance && corrupt.save() && fs::exists(directory/"progression.dat.corrupt"));
            fs::remove(directory/"progression.dat.corrupt");
            fs::remove(file);
            fs::remove(directory);
        }
        {
            meta::Profile maxed;
            CHECK(!maxed.buy(0));
            maxed.balance = maxed.earned = 1000;
            for (std::size_t i=0;i<meta::powers.size();++i) {
                for (int j=0;j<meta::powers[i].limit;++j) CHECK(maxed.buy(i));
                CHECK(!maxed.buy(i));
                if (!i) CHECK(maxed.balance==945);
            }
            GameState match(&game.window,&game.textureManager,&game.soundManager,maxed);
            match.begin();
            auto& p = *match.player;
            CHECK(p.getHealth()==16 && p.getCoins()==600 && p.price(100)==90);
            auto t = match.gameplayUI->createTower(0);
            CHECK(t->hitHundredths()==360 && t->criticalPercent()==225);
            CHECK(t->local().chance()==0 && t->local()[upgrades::EffectDuration]==0);
            CHECK(t->apply({upgrades::FireInfusion,0}) && t->local().chance()==15);
            CHECK(t->local()[upgrades::EffectDuration]==15 && t->local()[upgrades::ReactionDamage]==20);
            CHECK(t->apply({upgrades::Damage,0}) && t->hitHundredths()==369);
            CHECK(match.gameplayUI->prices.front()==45);
            while (t->apply({upgrades::Critical,2})) {}
            while (t->apply({upgrades::FireInfusion,2})) {}
            while (t->apply({upgrades::Range,2})) {}
            CHECK(t->local()[upgrades::Critical]==100 && t->local().chance()==100);
            CHECK(t->local()[upgrades::Range]==60 && !t->apply({upgrades::IceInfusion,0}));
            CHECK(t->local()[upgrades::Bounty]==20);
            CHECK(p.globals()[upgrades::Income]==15 && p.globals()[upgrades::Discount]==10);
            auto& w = *match.waveManager;
            CHECK(w.traps.barrierHP()==15 && w.traps.strength()>1.14f);
            p.decreaseHealth(5);
            for (int i=0;i<10;++i) {
                w.startNewWave();
                for (auto& e : w.enemies) e->setAlive(false);
                w.update(0);
            }
            CHECK(p.getHealth()==14 && p.getCoins()==830);
            CHECK(!maxed.reset() && maxed.levels.invested()==maxed.spent);
            CHECK(t->hitHundredths()==369);
        }
        for (auto difficulty : {Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}) {
            meta::Profile account;
            meta::Run run(account,difficulty);
            const int multiplier = difficulty==Difficulty::Easy ? 2 : difficulty==Difficulty::Medium ? 3 : 4;
            int base = 0;
            for (int wave=1;wave<=105;++wave) {
                const auto before = run.crystals();
                if (wave%5==0) base += wave/5;
                const auto expected = static_cast<meta::Points>(base*multiplier/2);
                CHECK(run.complete(wave)==expected-before);
                CHECK(run.complete(wave)==0 && run.complete(wave-1)==0);
                CHECK(run.crystals()==expected && account.balance==expected && account.earned==expected);
                CHECK(account.highestWave()==wave && account.spent==0);
            }
            meta::Run next(account,difficulty);
            CHECK(next.complete(5)==static_cast<meta::Points>(multiplier/2));
            CHECK(account.games==2 && account.highestWave()==105);
            CHECK(account.balance==run.crystals()+next.crystals());
        }

        game.applyTransition({Screen::Gameplay});
        auto& play = dynamic_cast<GameState&>(*game.activeState);
        const auto& account = game.progression;
        CHECK(account.games==0);
        play.level = Difficulty::Medium;
        play.begin();
        play.begin();
        CHECK(account.games==1);
        auto& waves = *play.waveManager;
        const int initial = play.player->getCoins();
        for (int wave=1;wave<=15;++wave) {
            waves.startNewWave();
            for (auto& unit : waves.enemies) unit->setAlive(false);
            play.update(0.02f);
            waves.update(0);
            CHECK(waves.completedWaves()==wave);
            if (wave==5 || wave==10 || wave==15) {
                CHECK(play.rewardTime>0 && play.rewardAmount==static_cast<meta::Points>(wave==5 ? 1 : wave==10 ? 3 : 5));
            }
            CHECK(play.player->getCoins()==initial+wave*balance::profile(play.level).waveReward);
            if (wave==5) CHECK(waves.crystalsEarned()==1);
            if (wave==10) CHECK(waves.crystalsEarned()==4);
        }
        CHECK(waves.crystalsEarned()==9 && account.balance==9);
        game.applyTransition({Screen::Menu});
        CHECK(account.games==1 && account.best[1]==15 && account.highestWave()==15);
        auto& retry = start();
        auto& second = *retry.waveManager;
        CHECK(second.crystalsEarned()==0 && account.games==2);
        for (int i=1;i<=10;++i) {
            second.startNewWave();
            for (auto& unit : second.enemies) unit->setAlive(false);
            if (i==10) retry.player->decreaseHealth(100);
            second.update(0);
        }
        CHECK(second.completedWaves()==9 && second.crystalsEarned()==1);
        game.applyTransition({Screen::GameOver,0,0,0,second.crystalsEarned()});
        CHECK(dynamic_cast<GameOverState&>(*game.activeState).earnedCP==1);
        CHECK(account.balance==10 && account.earned==10 && account.highestWave()==15);
        CHECK(account.best[0]==0 && account.best[2]==0);
    }

    void waves() {
        if (std::getenv("TD_GUI_CAPTURE")) {
            auto& match = start();
            auto& wave = *match.waveManager;
            wave.rng.seed(1043);
            wave.startNewWave();
            for (int i=0;i<720;++i) wave.update(static_cast<float>(balance::tick));
            sf::RenderTexture target;
            CHECK(target.create(1296,720));
            target.clear();
            match.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile("wave-units.png"));
            for (auto& unit : wave.enemies) unit->setLane(0);
            match.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile("wave-center.png"));
            // Synthetic crowd: pairs at equal progress, independent of production spacing.
            wave.enemies.clear();
            const auto origin = match.map->waypoints().front()-sf::Vector2f(24,24);
            for (int i=0;i<60;++i) {
                auto unit = std::make_unique<EnemyEasy>(origin,25,25,1,96,5,50,
                    match.map.get(),&game.textureManager,match.player.get());
                unit->setLane(i%2 ? 1.f : -1.f);
                unit->update(float(i/2+1)*.375f);
                wave.enemies.push_back(std::move(unit));
            }
            for (const auto point : match.map->waypoints()) {
                const auto cell = point+sf::Vector2f(-24,24);
                if (!match.map->canPlaceTower(cell.x/48,cell.y/48)) continue;
                auto tower = match.gameplayUI->createTower(0);
                tower->setPosition(cell.x,cell.y);
                match.towers.push_back(std::move(tower));
                if (match.towers.size()==3) break;
            }
            CHECK(match.towers.size()==3);
            match.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile("formation.png"));
            CHECK(wave.layers.size()==63);
            for (std::size_t i=1;i<wave.layers.size();++i)
                CHECK(wave.layers[i-1].y<=wave.layers[i].y);
        }
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            waves.startNewWave();
            auto& victim = *waves.enemies.front();
            victim.takeHit(1);
            const auto hurt = victim.pose().getTextureRect();
            CHECK(hurt.left==16*hurt.width);
            victim.advanceStatuses(.09,*match.player);
            CHECK(victim.pose().getTextureRect().left==17*hurt.width);
            for (auto& unit : waves.enemies) unit->setCarrier(false);
            CombatStats source;
            CHECK(source.hit(victim,100000,DamageKind::Standard,*match.player,0));
            for (std::size_t i=1;i<waves.enemies.size();++i) waves.enemies[i]->setAlive(false);
            waves.update(.01f);
            CHECK(!waves.getWaveExists() && waves.completedWaves()==1 && source.kills==1);
            CHECK(waves.remains.size()==1 && waves.remains[0].first.getTextureRect().left==18*hurt.width);
            match.paused = true;
            match.simulateFrame(1);
            CHECK(waves.remains[0].age==0);
            waves.update(.49f);
            CHECK(waves.remains.empty());
        }
        enemyRotation();
        frameRates();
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
                const auto spec = balance::wave(play.level,n);
                CHECK(enemy->getHealth() == spec.hp[type]);
                CHECK(enemy->getSpeed() == spec.speed);
                if (n > 1) CHECK(spec.hp[type] >= balance::wave(play.level,n-1).hp[type]);
                enemy->setAlive(false);
            }
            CHECK(std::equal(counts,counts+3,balance::wave(play.level,n).count.begin()));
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
        CHECK(path.remainingFraction()==0.5f && path.secondsUntilWave()==15);
        const auto track = fresh.gameplayUI->waveTrack;
        const auto button = fresh.gameplayUI->waveButton;
        CHECK(track.left+track.width/2 == button.left+button.width/2);
        CHECK(track.top > button.top+button.height);
        sf::RenderTexture timer;
        CHECK(timer.create(1296,720));
        auto checkTimer = [&](const char* name) {
            timer.clear();
            fresh.render(&timer);
            timer.display();
            const auto image = timer.getTexture().copyToImage();
            if (std::getenv("TD_GUI_CAPTURE")) CHECK(image.saveToFile(name));
            return image;
        };
        const auto half = checkTimer("hud-intermission.png");
        const auto trackY = static_cast<unsigned>(track.top+track.height/2);
        const auto trackX = [&](float fraction) {
            return static_cast<unsigned>(track.left+track.width*fraction);
        };
        CHECK(half.getPixel(trackX(.25f),trackY)==ui::theme::gold);
        CHECK(half.getPixel(trackX(.75f),trackY)!=ui::theme::gold);
        fresh.gameplayUI->mouseLeftPressed = true;
        fresh.gameplayUI->mouseRightPressed = true;
        fresh.gameplayUI->pollInput(false);
        CHECK(!fresh.gameplayUI->turretSelected() && !fresh.gameplayUI->RightMouseClick());
        CHECK(fresh.gameplayUI->cursorPosition().x < 0);
        path.update(14.5f);
        fresh.gameplayUI->update(fresh.towers);
        CHECK(path.secondsUntilWave()==1 && !path.getWaveExists());
        const auto last = checkTimer("hud-last-second.png");
        CHECK(last.getPixel(trackX(.07f),trackY)==ui::theme::bad);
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
        CHECK(ui.placing() && ui.paid == 0);
        click({350,70});
        CHECK(towers.size() == 3 && !ui.canBuy() && ui.preview.getColor().r > ui.preview.getColor().g);
        ui.cancelPurchase();
        CHECK(!ui.selection && play.player->getCoins() == balance::profile(play.level).money - 400);
    }

    void placementPreview() {
        auto& play = start();
        auto& ui = *play.gameplayUI;
        auto& towers = play.towers;
        const int before = play.player->getCoins();
        auto point = [&](sf::Vector2f pos, bool click) {
            ui.mousePos = pos;
            ui.mouseLeftPressedLastFrame = click;
            ui.mouseLeftPressed = false;
            ui.update(towers);
        };
        const auto icon = ui.menuTowers[1].getPosition()+sf::Vector2f(4,4);
        point(icon,true);
        CHECK(ui.placing() && !ui.freeCells.empty());
        CHECK(ui.buildSites.getVertexCount() == 4*ui.freeCells.size());
        for (const auto& cell : ui.freeCells) {
            CHECK(cell.top>=GameplayUI::barHeight && cell.top+cell.height<=GameplayUI::tabsTop);
            CHECK(cell.left>=0 && cell.left+cell.width<=1296);
            for (const auto* structure : {&play.cave,&play.gate}) {
                const auto bounds = structure->getGlobalBounds();
                CHECK(!bounds.contains(cell.left+24,cell.top+24));
            }
        }
        for (auto position : {sf::Vector2f(984,72),{24,552},{1272,552},{600,504}}) {
            point(position,false);
            CHECK(ui.canBuy());
        }
        point({24,play.map->getPathTile().y-48},true);
        CHECK(!ui.canBuy() && towers.empty());
        point({1272,play.map->getEndTilePosition().y-48},true);
        CHECK(!ui.canBuy() && towers.empty());
        point({600,600},true);
        CHECK(!ui.canBuy() && towers.empty());
        point({-2,72},true);
        CHECK(!ui.canBuy() && towers.empty());
        point(play.map->waypoints()[2],true);
        CHECK(!ui.canBuy() && towers.empty());
        point({264,72},false);
        CHECK(ui.canBuy() && ui.preview.getColor().a < 255);
        CHECK(ui.previewRange.getRadius() == static_cast<float>(balance::towers[1].radius));
        CHECK(ui.previewRange.getPosition() == ui.preview.getPosition());
        if (std::getenv("TD_GUI_CAPTURE")) {
            sf::RenderTexture target;
            CHECK(target.create(1296,720));
            play.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile("placement.png"));
        }
        sf::Event esc{};
        esc.type = sf::Event::KeyPressed;
        esc.key.code = sf::Keyboard::Escape;
        play.handleInput(esc);
        CHECK(!ui.placing() && play.transition().screen == Screen::Stay);
        CHECK(play.player->getCoins() == before);
        point(icon,true);
        ui.mouseRightPressedLastFrame = true;
        point({264,72},true);
        CHECK(!ui.placing() && towers.empty() && play.player->getCoins() == before);
    }

    void magneticPlacement() {
        auto& play = start();
        auto& ui = *play.gameplayUI;
        auto& towers = play.towers;
        const auto move = [&](sf::Vector2f pos, bool click = false, float dt = 1.f/60) {
            ui.mousePos = pos;
            ui.mouseLeftPressedLastFrame = click;
            ui.mouseLeftPressed = false;
            ui.update(towers,dt);
        };
        auto icon = ui.menuTowers[0].getPosition()+sf::Vector2f(4,4);
        float reference = 0;
        for (int fps : {30,60,120,240}) {
            move(icon,true);
            move({70,75});
            CHECK(ui.preview.getPosition() == sf::Vector2f(72,72));
            // The common edge is x=96. Jitter inside the dead band must not switch cells.
            for (float x : {95.f,97.f,95.f,98.f}) {
                move({x,72});
                CHECK(ui.targetCell && ui.targetCell->left == 48);
            }
            for (int i = 0; i < fps/30; ++i) move({102,72},false,1.f/static_cast<float>(fps));
            CHECK(ui.targetCell && ui.targetCell->left == 96);
            const float x = ui.preview.getPosition().x;
            CHECK(x > 72 && x < 120);
            if (fps == 30) reference = x;
            CHECK(std::abs(x-reference) < 0.001f);
            move({94,72});
            CHECK(ui.targetCell && ui.targetCell->left == 96);
            move({90,72});
            CHECK(ui.targetCell && ui.targetCell->left == 48);
            move({-1,72},true);
            CHECK(!ui.targetCell && towers.empty());
            move(play.map->waypoints()[1],true);
            CHECK(!ui.targetCell && towers.empty());
            ui.cancelPurchase();
        }
        move(icon,true);
        move({72,72});
        move({115,72},true,0.001f);
        CHECK(towers.size() == 1 && towers.front()->getPosition() == sf::Vector2f(96,48));
        move(icon,true);
        move({95,72});
        move({97,72},true);
        CHECK(!ui.canBuy() && towers.size() == 1);
        ui.cancelPurchase();
        CHECK(play.player->getCoins() == balance::profile(play.level).money - balance::towers[0].price);
        for (auto pos : {sf::Vector2f(984,72),{24,552},{1272,552},{600,504}}) {
            move(icon,true);
            move(pos,true);
            CHECK(!ui.placing() && towers.back()->getPosition()==pos-sf::Vector2f(24,24));
            move(icon,true);
            move(pos,true);
            CHECK(!ui.canBuy() && ui.placing());
            ui.cancelPurchase();
        }
    }

    void hitboxes() {
        auto& play = start();
        play.waveManager->startNewWave();
        auto& enemies = play.waveManager->getEnemies();
        CHECK(!enemies.empty());
        for (auto& unit : enemies) unit->setPosition({-500,0});
        auto& enemy = *enemies.front();
        const auto& art = game.textureManager.getWorldAtlas().towers;
        const sf::Vector2f pos(240,240);
        const sf::FloatRect cell(pos,{48,48});
        enemy.setPosition(pos);
        enemy.sprite.setTextureRect({0,0,9,13});
        enemy.sprite.setOrigin(2,7);
        enemy.sprite.setScale(3,5);
        enemy.sprite.setRotation(45);
        enemy.sprite.move(80,40);
        CHECK(enemy.getGlobalBounds() == cell);

        auto tower = play.gameplayUI->createTower(0);
        tower->sprite = art.sprite("archer");
        tower->sprite.setScale(0.2f,0.3f);
        tower->setPosition(pos.x,pos.y);
        tower->sprite.setRotation(90);
        tower->sprite.setOrigin(0,0);
        CHECK(tower->footprint() == cell);
        CHECK(tower->rangeCoverage.getPosition() == sf::Vector2f(264,264));
        CHECK(tower->detectEnemies() == &enemy);
        tower->handleMouseInteraction({288,264});
        CHECK(!tower->showRange);
        tower->handleMouseInteraction({287,264});
        CHECK(tower->showRange);

        // A coincident target must not turn a zero visual pivot into division by zero.
        tower->fire(enemy);
        tower->projectile->update(0.05f);
        CHECK(tower->projectile->getPosition() == sf::Vector2f(291,240));

        // At x=232 the right edge only touches the enemy. One unit later it hits.
        enemy.setHealth(100);
        const sf::Vector2f startPos(168,240), heading(1,0), muzzle(180,212);
        auto& shot = tower->projectile;
        shot.emplace(art.texture(),startPos,heading,64.f,muzzle);
        CHECK(shot->visualCenter() == muzzle);
        shot->update(1.f);
        CHECK(shot->visualCenter() == sf::Vector2f(236,244));
        CHECK(shot->getGlobalBounds() == sf::FloatRect(232,240,8,8));
        tower->checkCollisions();
        CHECK(shot && enemy.getHealth() == 100);
        shot->update(1.f/64);
        tower->checkCollisions();
        CHECK(!shot && enemy.getHealth() < 100);
    }

    void towerRotation() {
        auto& play = start();
        play.waveManager->startNewWave();
        auto& enemies = play.waveManager->getEnemies();
        for (auto& unit : enemies) unit->setPosition({-500,0});
        auto& enemy = *enemies.front();
        const sf::Vector2f pos(240,240), hub(264,264);
        sf::RenderTexture poses;
        CHECK(poses.create(576,384));
        poses.clear({84,107,55});
        for (std::size_t id = 0; id < 3; ++id) {
            auto tower = play.gameplayUI->createTower(id);
            tower->setPosition(pos.x,pos.y);
            auto capture = [&](int row) {
                poses.setView(sf::View(sf::FloatRect(232.f-64.f*static_cast<float>(id),
                                                     232.f-64.f*static_cast<float>(row),192,128)));
                sf::VertexArray storage;
                SpriteBatch batch(poses,storage);
                tower->render(batch);
            };
            CHECK(tower->base.getTexture() == tower->weapon.getTexture());
            CHECK(tower->base.getTextureRect() == tower->textureManager->getWorldAtlas().towers.at(Tower::art[id].base).rect);
            CHECK(tower->sprite.getPosition() == hub);
            const auto cell = tower->footprint();
            CHECK(cell == sf::FloatRect(240,240,48,48));
            enemy.setPosition(pos+sf::Vector2f(96,0));
            for (int fps : {30,60,144,240}) {
                tower->sprite.setRotation(0);
                tower->cooldown = 1.f;
                const float dt = 1.f/static_cast<float>(fps);
                for (int frame = 1; frame <= fps/2; ++frame) {
                    tower->update(dt);
                    const auto expected = std::min(90.f, balance::towerTurnDegreesPerSecond*dt*static_cast<float>(frame));
                    CHECK(std::abs(tower->sprite.getRotation()-expected) < 0.001f);
                    CHECK(tower->footprint() == cell);
                    CHECK(tower->detectEnemies() == &enemy);
                }
            }
            CHECK(std::abs(tower->muzzle().x-296.f) < 0.001f);
            CHECK(std::abs(tower->muzzle().y-264.f) < 0.001f);
            CHECK(tower->base.getRotation() == 0.f && tower->base.getPosition() == hub);
            CHECK(tower->posedWeapon().getRotation() == 0.f);
            capture(0);
            enemy.setPosition(pos+sf::Vector2f(0,-96));
            tower->sprite.setRotation(354);
            tower->update(3.f/balance::towerTurnDegreesPerSecond);
            CHECK(std::abs(tower->sprite.getRotation()-357) < 0.001f);
            tower->update(0.02f);
            CHECK(tower->sprite.getRotation() == 0.f);
            enemy.setPosition(pos+sf::Vector2f(-96,0));
            tower->cooldown = 0;
            tower->update(0.f);
            CHECK(tower->projectile && tower->cooldown == tower->interval());
            CHECK(tower->kick == 1.f);
            CHECK(tower->posedWeapon().getRotation() == (id == 1 ? 0.f : 270.f));
            capture(1);
            CHECK(tower->projectile->visualCenter() == tower->muzzle());
            tower->update(0.05f);
            CHECK(std::abs(tower->sprite.getRotation()-324.f) < 0.001f);
            CHECK(tower->projectile->getPosition() == sf::Vector2f(221,240));
            tower->fire(enemy);
            CHECK(tower->projectile->visualCenter() == tower->muzzle());
            CHECK(tower->apply({upgrades::Range,0}));
            CHECK(tower->rangeCoverage.getPosition() == hub);
            CHECK(tower->footprint() == cell);
            enemy.setPosition({-500,0});
            const auto held = tower->sprite.getRotation();
            tower->update(1.f);
            CHECK(tower->sprite.getRotation() == held);
            CHECK(tower->kick == 0.f && tower->base.getPosition() == hub);
        }
        poses.display();
        if (std::getenv("TD_GUI_CAPTURE"))
            CHECK(poses.getTexture().copyToImage().saveToFile("tower-poses.png"));
    }

    void trapsTest() {
        using enum TrapKind;
        auto& play = start();
        auto& w = *play.waveManager;
        auto& ui = *play.gameplayUI;
        auto& field = w.traps;
        const auto& route = play.map->waypoints();
        auto click = [&](sf::Vector2f pos) {
            ui.mousePos = pos;
            ui.mouseLeftPressedLastFrame = true;
            ui.mouseLeftPressed = false;
            ui.update(play.towers);
        };
        auto capture = [&](const char* file) {
            if (!std::getenv("TD_GUI_CAPTURE")) return;
            sf::RenderTexture target;
            CHECK(target.create(1296,720));
            play.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile(file));
        };
        click({196,606});
        CHECK(ui.trapTab && !ui.placing());
        CHECK(!field.place(0,Barricade,w.enemies));
        CHECK(!field.place(route.size()-1,Barricade,w.enemies));
        CHECK(play.player->apply({upgrades::Discount,2}));
        int budget = play.player->getCoins();
        for (std::size_t k=0;k<balance::traps.size();++k) {
            auto rect = ui.itemBox(k);
            click({rect.left+10,rect.top+10});
            CHECK(ui.placing() && ui.paid == play.player->price(balance::traps[k].price));
            budget -= ui.paid;
            click({72,72});
            CHECK(ui.placing() && !ui.canBuy());
            if (k) {
                click(route[1]);
                CHECK(!ui.canBuy() && ui.placing());
            }
            click(route[1+k]);
            CHECK(!ui.placing() && field.at(1+k)->kind == static_cast<TrapKind>(k));
            CHECK(play.player->getCoins() == budget && play.towers.empty());
        }
        capture("traps.png");
        const auto& atlas = game.textureManager.getWorldAtlas();
        for (std::size_t i=0;i<balance::traps.size();++i) {
            const auto* expected = i==static_cast<std::size_t>(Barricade)
                ? &atlas.environment.texture() : &atlas.traps.texture();
            CHECK(ui.trapIcons[i].getTexture()==expected);
            CHECK(ui.trapActive[i].getTexture()==expected);
            CHECK(ui.trapCooling[i].getTexture()==expected);
        }
        CHECK(ui.inspectTrap(route[2]) && ui.showingTrap());
        capture("barricade.png");
        CHECK(ui.inspectTrap(route[2]) && !ui.showingTrap());
        click({318,650});
        click({70,606});
        CHECK(!ui.trapTab && !ui.placing() && budget == play.player->getCoins());
        w.startNewWave();
        constexpr float step = static_cast<float>(balance::tick);
        auto advance = [&](int ticks) { for (int i=0;i<ticks;++i) w.update(step); };
        advance(36);
        CHECK(field.at(1)->flash > 0);
        const int initialHP = field.at(2)->hp;
        bool attacked = false;
        for (int i=0;i<200;++i) {
            advance(1);
            if (!attacked && field.at(2) && field.at(2)->hp < initialHP) {
                const auto swing = w.enemies.front()->pose().getTextureRect();
                CHECK(swing.left/swing.width>=10 && swing.left/swing.width<16);
                attacked = true;
            }
        }
        CHECK(attacked);
        CHECK(field.at(1)->flash == 0);
        CHECK(field.at(2) && field.at(2)->hp < balance::trap(Barricade).hp);
        for (std::size_t i=1;i<w.enemies.size();++i)
            CHECK(w.enemies[i-1]->travelled-w.enemies[i]->travelled >= balance::queueSpacing-0.01);
        advance(600);
        CHECK(!field.at(2));
        advance(2400);
        CHECK(!w.getWaveExists() && w.completedWaves()==1);
        CHECK(!field.at(5) && field.at(3)->combat.damageHundredths>0);
        CHECK(field.at(4)->triggers && field.at(6)->triggers);
        CHECK(!field.at(1) && field.available(1,Slow,w.enemies));
        CHECK(field.at(3)->wavesLeft==1 && field.at(4)->wavesLeft==1 && field.at(6)->wavesLeft==1);
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            auto& traps = waves.traps;
            auto place = [&](std::size_t i, TrapKind kind) { CHECK(traps.place(i,kind,waves.enemies)); };
            auto finish = [&] {
                for (auto& unit : waves.enemies) unit->setAlive(false);
                waves.update(step);
                CHECK(!waves.getWaveExists());
            };
            place(2,Barricade);
            place(3,Spike);
            place(4,Mine);
            waves.update(1.f);
            CHECK(traps.at(3)->wavesLeft==2);
            waves.startNewWave();
            place(5,Slow);
            CHECK(match.gameplayUI->inspectTrap(match.map->waypoints()[5]));
            finish();
            match.gameplayUI->update(match.towers);
            CHECK(!match.gameplayUI->showingTrap());
            CHECK(!traps.at(4) && !traps.at(5) && traps.at(3)->wavesLeft==1);
            place(5,Poison);
            waves.update(5.f);
            CHECK(traps.at(5)->wavesLeft==2 && traps.at(3)->wavesLeft==1);
            waves.startNewWave();
            finish();
            CHECK(!traps.at(3) && traps.at(5)->wavesLeft==1);
            CHECK(traps.at(2)->hp==balance::trap(Barricade).hp);
            place(3,Freeze);
            CHECK(traps.at(3)->wavesLeft==2);
        }
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            auto& owner = *match.player;
            waves.startNewWave();
            CombatStats fire, poison;
            auto& victim = *waves.enemies.front();
            victim.setHealth(100);
            victim.applyStatus(Element::Fire,fire);
            waves.update(0.25f); // no traps on this map
            victim.applyStatus(Element::Fire,fire);
            victim.advanceStatuses(0.25,owner);
            CHECK(fire.elementalHundredths==200);
            victim.advanceStatuses(3.75,owner);
            CHECK(!victim.burning.remaining && fire.damageHundredths==1600);
            for (int i=0;i<6;++i) victim.applyStatus(Element::Poison,poison);
            CHECK(victim.poisonCount()==5);
            victim.applyStatus(Element::Lightning,fire);
            victim.advanceStatuses(6,owner);
            CHECK(poison.elementalHundredths==6300 && victim.poisonCount()==0);
            victim.applyStatus(Element::Ice,fire);
            CHECK(victim.advanceStatuses(1,owner)==0.75);
            victim.applyStatus(Element::Ice,fire);
            victim.applyStatus(Element::Ice,fire);
            CHECK(victim.advanceStatuses(2,owner)==0.5);
            victim.freeze(1.5);
            CHECK(!victim.frozen);
            victim.advanceStatuses(2,owner);
            victim.setBoss(true);
            victim.freeze(1.5);
            CHECK(victim.frozen>0 && victim.frozen<1);
            CHECK(waves.enemies.size()>=4);
            for (auto& unit : waves.enemies) {
                unit->setPosition(victim.getPosition());
                unit->travelled = 1;
                unit->setHealth(100);
            }
            waves.applyLightning(victim,fire);
            CHECK(fire.elementalHundredths==2200 && waves.enemies[1]->shocked
                  && waves.enemies[2]->shocked && !waves.enemies[3]->shocked);
            victim.setHealth(1);
            victim.applyStatus(Element::Poison,poison,20);
            victim.applyStatus(Element::Fire,fire);
            victim.advanceStatuses(2,owner);
            CHECK(fire.kills==1 && poison.kills==0 && fire.coins>0);
        }
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            auto& owner = *match.player;
            waves.startNewWave();
            CombatStats stats;
            using enum Element;
            auto checkPair = [&](Element a, Element b, Reaction expected, int bonus) {
                auto& unit = *waves.enemies.front();
                unit.advanceStatuses(12,owner);
                unit.setHealth(200);
                for (auto& other : waves.enemies) other->travelled = -1;
                unit.travelled = 1;
                const auto before = stats.reactionHundredths;
                if (b == None) unit.freeze(1.5);
                else unit.applyStatus(a,stats);
                unit.applyStatus(b,stats);
                CHECK(TrapField::react(unit,b,waves.enemies,stats,owner,400)==expected);
                CHECK(TrapField::react(unit,b,waves.enemies,stats,owner,400)==Reaction::None);
                if (expected==Reaction::Superconduct) stats.hit(unit,400,DamageKind::Standard,owner,0);
                if (expected==Reaction::FrostVenom) unit.advanceStatuses(9,owner);
                CHECK(stats.reactionHundredths-before==bonus);
            };
            checkPair(Ice,None,Reaction::Shatter,400);
            checkPair(Fire,Element::Poison,Reaction::ToxicExplosion,800);
            checkPair(Ice,Lightning,Reaction::Superconduct,100);
            checkPair(Fire,Lightning,Reaction::Overload,300);
            checkPair(Fire,Ice,Reaction::ThermalShock,200);
            checkPair(Element::Poison,Lightning,Reaction::ToxicChain,0);
            checkPair(Element::Poison,Ice,Reaction::FrostVenom,450);
            CHECK(stats.reactions==7);
            auto& target = *waves.enemies[0];
            for (auto& other : waves.enemies) {
                other->setPosition({360,240});
                other->travelled = 1;
                other->setHealth(200);
            }
            target.applyStatus(Lightning,stats);
            target.applyStatus(Element::Poison,stats);
            CHECK(TrapField::react(target,Element::Poison,waves.enemies,stats,owner,400)==Reaction::ToxicChain);
            CHECK(std::count_if(waves.enemies.begin(),waves.enemies.end(),
                  [](auto& unit){ return unit->poisonCount()==1; })==4);
            target.applyStatus(Fire,stats);
            CHECK(TrapField::react(target,Fire,waves.enemies,stats,owner,400)==Reaction::None);
            target.advanceStatuses(1,owner);
            waves.enemies[1]->setHealth(1);
            waves.enemies[2]->setPosition({600,240});
            waves.enemies[3]->travelled = -1;
            const auto prior = stats.reactionHundredths;
            CHECK(TrapField::react(target,Fire,waves.enemies,stats,owner,400,0,1.5)==Reaction::ToxicExplosion);
            CHECK(!target.poisonCount() && !target.burning.remaining && stats.kills==1);
            CHECK(stats.reactionHundredths-prior==100+1200*static_cast<int>(waves.enemies.size()-3));
            CHECK(waves.enemies[2]->getHealth()==200 && waves.enemies[3]->getHealth()==200);
        }
        for (auto level : {Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}) {
            GameState run(&game.window,&game.textureManager,&game.soundManager,game.progression);
            run.level = level;
            run.regenerate(MapGenerationConfig::preset(level,1234));
            run.begin();
            auto& waves = *run.waveManager;
            waves.startNewWave();
            auto& enemy = *waves.enemies.front();
            enemy.setHealth(200);
            auto tower = run.gameplayUI->createTower(0);
            tower->setPosition(288,192);
            for (int i=0;i<3;++i) CHECK(tower->apply({upgrades::FireInfusion,2}));
            CHECK(!tower->apply({upgrades::IceInfusion,0}));
            CHECK(tower->apply({upgrades::ElementalDamage,2}));
            CHECK(tower->apply({upgrades::EffectDuration,1}));
            CHECK(tower->apply({upgrades::ReactionDamage,2}));
            auto shoot = [&] {
                tower->fire(enemy);
                enemy.setPosition(tower->projectile->getPosition());
                tower->checkCollisions();
            };
            shoot();
            CHECK(enemy.burning.remaining>4.79 && enemy.burning.remaining<4.81);
            enemy.advanceStatuses(.5,*run.player);
            CHECK(tower->stats().elementalHundredths==240);
            enemy.freeze(1.5);
            shoot();
            CHECK(tower->stats().reactions==1 && tower->stats().reactionHundredths==195);
            CHECK(!enemy.frozen && !enemy.burning.remaining);
            if (std::getenv("TD_GUI_CAPTURE") && level==Difficulty::Easy) {
                sf::RenderTexture target;
                CHECK(target.create(1296,720));
                target.clear({159,201,97});
                sf::VertexArray mesh(sf::Quads);
                int i = 0;
                for (auto e : {Element::Fire,Element::Ice,Element::Poison,Element::Lightning}) {
                    auto& unit = *waves.enemies[static_cast<std::size_t>(++i)];
                    unit.setPosition({float(i*240),300});
                    unit.applyStatus(e,tower->combat);
                    if (e==Element::Ice) unit.freeze(1.5);
                    unit.render(&target);
                    sf::VertexArray storage;
                    SpriteBatch batch(target,storage);
                    unit.drawStatus(batch);
                    unit.appendEffects(mesh);
                }
                target.draw(mesh);
                target.display();
                CHECK(target.getTexture().copyToImage().saveToFile("elements.png"));
            }
        }
        for (auto kind : {Spike,Poison,Freeze,Mine,Barricade}) {
            auto& gameState = start();
            auto& waves = *gameState.waveManager;
            auto& traps = waves.traps;
            waves.startNewWave();
            auto& units = waves.enemies;
            auto& first = *units[0];
            first.setHealth(100);
            units[1]->setHealth(100);
            CHECK(traps.place(2,kind,units));
            auto ticks = [&](int n) { for (int i=0;i<n;++i) waves.update(step); };
            ticks(40);
            CHECK(!traps.place(1,Barricade,units));
            ticks(40);
            if (kind==Spike) {
                CHECK(first.getHealth()==92 && traps.at(2)->cooldown>0);
                ticks(60);
                CHECK(units[1]->getHealth()==100);
            } else if (kind==Poison) {
                ticks(740);
                CHECK(first.getHealth()==88 && first.poisonCount()==0);
                CHECK(traps.at(2)->combat.damageHundredths>=1200);
            } else if (kind==Mine) {
                CHECK(!traps.at(2) && first.getHealth()==72 && units[1]->getHealth()==72);
                CHECK(traps.place(2,Slow,units));
            } else if (kind==Freeze) {
                const auto stopped = first.travelled;
                ticks(80);
                CHECK(first.frozen>0 && first.travelled==stopped);
                ticks(120);
                CHECK(first.travelled>stopped && traps.at(2)->cooldown>0);
            } else {
                CHECK(first.travelled<51 && traps.at(2)->hp<balance::trap(Barricade).hp);
                ticks(750);
                CHECK(!traps.at(2) && first.travelled>100);
            }
        }
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            waves.startNewWave();
            waves.enemies.resize(1);
            auto& carrier = *waves.enemies.front();
            carrier.setCarrier(true);
            carrier.setHealth(1);
            const int expected = match.player->getCoins()+carrier.getCoins()+balance::profile(match.level).waveReward;
            CHECK(waves.traps.place(1,Mine,waves.enemies));
            match.simulateFrame(0.5);
            CHECK(waves.choices()==1 && match.draft->active() && match.player->getCoins()==expected);
            CHECK(!waves.traps.at(1) && waves.secondsUntilWave()==0);
        }
        {
            auto& match = start();
            auto& waves = *match.waveManager;
            const auto& points = match.map->waypoints();
            std::size_t corner = 1;
            while (corner+1<points.size() && points[corner+1].y==points.front().y) ++corner;
            CHECK(corner+2<points.size());
            CHECK(waves.traps.place(corner+1,Barricade,waves.enemies));
            waves.startNewWave();
            const auto& front = *waves.enemies[0];
            for (int i=0; i<1500 && waves.traps.at(corner+1)->triggers<2; ++i) waves.update(step);
            CHECK(waves.traps.at(corner+1)->triggers==2);
            CHECK(std::abs(front.travelled-match.map->cumulativeDistances()[corner])<0.01);
            CHECK(front.sprite.getRotation()==(points[corner+1].y>points[corner].y ? 90.f : 270.f));
            for (int i=0; i<750; ++i) waves.update(step);
            CHECK(!waves.traps.at(corner+1) && front.travelled>match.map->cumulativeDistances()[corner+1]);
        }
        for (auto level : {Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}) {
            double progress = -1;
            for (int fps : {30,60,144,240}) {
                GameState run(&game.window,&game.textureManager,&game.soundManager,game.progression);
                run.level = level;
                run.regenerate(MapGenerationConfig::preset(level,1234));
                run.begin();
                auto& waves = *run.waveManager;
                CHECK(waves.traps.place(1,Slow,waves.enemies));
                CHECK(waves.traps.place(2,Poison,waves.enemies));
                CHECK(waves.traps.place(3,Freeze,waves.enemies));
                CHECK(waves.traps.place(5,Barricade,waves.enemies));
                waves.startNewWave();
                // Allow the full 1.5 s freeze and travel to the barricade.
                for (int f=0;f<fps*4;++f) run.simulateFrame(1.0/fps);
                const auto& unit = *waves.enemies[0];
                if (progress<0) progress=unit.travelled;
                CHECK(std::abs(progress-unit.travelled)<0.001 && unit.poisonCount()>0);
                CHECK(waves.traps.at(5)->hp<balance::trap(Barricade).hp);
            }
        }
    }

    void individualStats() {
        auto& play = start();
        auto& waves = *play.waveManager;
        auto& owner = *play.player;
        auto& ui = *play.gameplayUI;
        play.towers.push_back(ui.createTower(0));
        auto& a = *play.towers.front();
        a.setPosition(96,96);
        waves.startNewWave();
        play.towers.push_back(ui.createTower(0));
        auto& b = *play.towers.back();
        b.setPosition(192,96);
        CHECK(a.builtForWave() == 1 && b.wavesSurvived() == 0);
        auto& target = *waves.enemies[0];
        target.setHealth(4);
        const auto initial = owner.getCoins();
        CHECK(a.apply({upgrades::Damage,0}));
        for (int i=0; i<10; ++i) CHECK(b.apply({upgrades::Critical,2}));
        CHECK(b.apply({upgrades::Bounty,2}));
        auto shoot = [&](Tower& t) {
            t.fire(target);
            target.setPosition(t.projectile->getPosition());
            t.checkCollisions();
        };
        CHECK(play.upgradeUI.inspect({210,120},play.towers));
        sf::RenderTexture panel;
        CHECK(panel.create(1296,720));
        auto renderPanel = [&] {
            panel.clear();
            play.render(&panel);
            panel.display();
            return panel.getTexture().copyToImage();
        };
        auto before = renderPanel();
        shoot(a);
        CHECK(a.stats().shots == 1 && a.stats().damageHundredths == 309 && a.stats().kills == 0);
        shoot(b);
        auto after = renderPanel();
        bool changed = false;
        // Kills in the Attributes value column.
        for (unsigned y=353; y<382; ++y)
            for (unsigned x=1076; x<1251; ++x)
                changed |= before.getPixel(x,y) != after.getPixel(x,y);
        CHECK(changed && play.upgradeUI.inspecting());
        if (std::getenv("TD_GUI_CAPTURE")) CHECK(after.saveToFile("tower-combat.png"));
        CHECK(b.stats().criticalHits == 1 && b.stats().kills == 1 && b.stats().damageHundredths == 91);
        CHECK(b.stats().coins == 8 && owner.getCoins() == initial+8 && a.stats().coins == 0);
        CHECK(!a.combat.hit(target,500,DamageKind::Poison,owner,0));
        CHECK(a.stats().kills == 0 && a.stats().damageHundredths == 309);
        for (int i=1; i<=2; ++i) {
            auto& victim = *waves.enemies[static_cast<std::size_t>(i)];
            victim.setHealth(2);
            CHECK(!a.combat.hit(victim,125,DamageKind::Explosion,owner,0));
            CHECK(b.combat.hit(victim,100,DamageKind::Poison,owner,20));
        }
        CHECK(a.stats().damageHundredths == 559 && b.stats().damageHundredths == 241);
        CHECK(b.stats().kills == 3 && b.stats().coins == owner.getCoins()-initial);
        CHECK(b.stats().criticalHits == 1 && b.stats().shots == 1);
        for (auto& enemy : waves.enemies) enemy->setAlive(false);
        waves.update(0.f);
        waves.update(0.f);
        CHECK(a.wavesSurvived() == 1 && b.wavesSurvived() == 1);
        auto next = ui.createTower(0);
        CHECK(next->wavesSurvived() == 0 && next->builtForWave() == 2);
        CHECK(next->apply({upgrades::Range,0}));
        for (int i=0; i<4; ++i) CHECK(next->apply({upgrades::Range,2}));
        CHECK(next->upgradesTaken().back().amount == 10);
        auto& fresh = start();
        auto clean = fresh.gameplayUI->createTower(0);
        CHECK(clean->stats().shots == 0 && clean->stats().kills == 0 && clean->wavesSurvived() == 0);
    }

    void combat() {
        individualStats();
        towerRotation();
        placementPreview();
        magneticPlacement();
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
        const auto barY = unsigned(first.pose().getPosition().y-46);
        overlay.clear(sf::Color::Transparent);
        first.drawHealthOnHover(overlay, {0,0});
        overlay.display();
        CHECK(overlay.getTexture().copyToImage().getPixel(70,barY).a == 0);
        first.drawHealthOnHover(overlay, {80,80});
        overlay.display();
        const auto image = overlay.getTexture().copyToImage();
        CHECK(image.getPixel(70,barY).g > 100 && image.getPixel(105,barY).g < 100);
        first.setHealth(30);
        sf::Vector2f queued(-500,0);
        for (auto& enemy : enemies) enemy->setPosition(queued);
        constexpr int ranges[]{120, 176, 158}, damage[]{3, 13, 7}, intervals[]{425, 758, 200};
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
        CHECK(!first.getAlive() && play.player->getScore() == 75 && play.player->getCoins() == 107);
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
        const auto bytes=fs::file_size("HighsSores.txt");
        over.savePlayerScore("");
        over.savePlayerScore("bad name");
        CHECK(fs::file_size("HighsSores.txt")==bytes);
        over.savePlayerScore("Test99");
        game.applyTransition({Screen::HighScores});
        auto& list = dynamic_cast<HighScoresState&>(*game.activeState);
        CHECK(list.highScores.size() == 2 && list.rows.size() == 2);
        CHECK(list.highScores[0] == std::make_tuple("Test99", 500, 1, 25));
        CHECK(list.highScores[1] == std::make_tuple("Old", 10, 2, 3));
        CHECK(list.rows[1][3]=="2:03");
        {
            std::ofstream sample("HighsSores.txt",std::ios::app);
            int points=10100;
            for (auto name : {"Aster","Rowan","Elara","Thorne","Sable","Mira","Orin","Kael","Lumen"}) {
                sample << name << ' ' << points << ' ' << points/500 << ' ' << points%57 << '\n';
                points-=825;
            }
        }
        game.applyTransition({Screen::HighScores});
        auto& full=dynamic_cast<HighScoresState&>(*game.activeState);
        CHECK(full.rows.size()==8 && full.rows.front()[1]=="Aster" && full.rows.back()[1]=="Kael");
        fs::current_path(base);
        if (std::getenv("TD_GUI_CAPTURE")) {
            for (auto size : screenSizes) {
                if (size.x>sf::Texture::getMaximumSize()) continue;
                sf::RenderTexture target;
                CHECK(target.create(size.x,size.y));
                Display::fitView(target);
                full.render(&target);
                target.display();
                CHECK(target.getTexture().copyToImage().saveToFile("leaderboard-"+std::to_string(size.x)+".png"));
            }
        }
        fs::remove(scratch / "HighsSores.txt");
        fs::remove(scratch);
    }

    void checkHeartRendering(const GameplayUI& ui) {
        sf::RenderTexture target;
        CHECK(target.create(320,40));
        const auto& sheet=game.textureManager.getUIAtlas()[Sheet::General].texture();
        const auto draw=[&](bool batch) {
            if (batch) target.draw(ui.healthQuads,&sheet);
            else for (const auto& heart : ui.healthSprites) target.draw(heart);
        };
        const auto frame=[&](bool batch) {
            target.clear();
            draw(batch);
            target.display();
            return target.getTexture().copyToImage();
        };
        const auto original=frame(false), grouped=frame(true);
        for (unsigned y=0;y<40;++y) for (unsigned x=0;x<320;++x)
            CHECK(original.getPixel(x,y)==grouped.getPixel(x,y));
        if (std::getenv("TD_HUD_BENCH")) {
            for (bool batch : {false,true}) {
                sf::Clock timer;
                for (int i=0;i<2000;++i) draw(batch);
                target.display();
                std::cout << "Hearts draws " << (batch ? 1 : ui.healthSprites.size())
                          << " us/strip " << static_cast<double>(timer.getElapsedTime().asMicroseconds())/2000.0 << '\n';
            }
        }
    }

    void hearts() {
        for (auto level : {Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}) {
            game.applyTransition({Screen::Gameplay});
            auto& play = dynamic_cast<GameState&>(*game.activeState);
            play.level = level;
            play.begin();
            auto& p = *play.player;
            auto& ui = *play.gameplayUI;
            CHECK(p.getHealth() == balance::profile(level).hp && p.getMaxHP() == p.getHealth());
            for (;;) {
                const int cap = p.getMaxHP();
                for (int hp = cap; hp >= 0; --hp) {
                    ui.updateHealth();
                    CHECK(ui.healthSprites.size() == static_cast<std::size_t>((cap+1)/2));
                    CHECK(ui.healthQuads.getVertexCount()==4*ui.healthSprites.size());
                    int represented = 0;
                    for (auto& heart : ui.healthSprites) {
                        auto b = heart.getGlobalBounds();
                        CHECK(b.width > 0 && b.left>=153 && b.left+b.width<=271 &&
                              b.top>=0 && b.top+b.height<=GameplayUI::barHeight);
                        const auto& icons = game.textureManager.getUIAtlas()[Sheet::General];
                        CHECK(heart.getTexture()==&icons.texture());
                        if (heart.getTextureRect()==icons.at("heart").rect) represented += 2;
                        else if (heart.getTextureRect()==icons.at("half").rect) ++represented;
                        else CHECK(heart.getTextureRect()==icons.at("empty").rect);
                    }
                    CHECK(represented == hp);
                    if (level==Difficulty::Medium && cap==upgrades::hpLimit && hp==cap-3) {
                        checkHeartRendering(ui);
                    }
                    p.decreaseHealth(1);
                }
                p.increaseHealth(cap+5);
                CHECK(p.getHealth() == cap);
                if (!p.apply({upgrades::Capacity,0})) break;
                CHECK(p.getHealth() == cap+1 && p.getMaxHP() == cap+1);
            }
            CHECK(p.getMaxHP() == upgrades::hpLimit);
        }
    }

    void upgradesTest() {
        hearts();
        using namespace upgrades;
        Modifiers local;
        CHECK(!local.available(EffectDuration) && !local.available(ReactionDamage));
        for (int i=0;i<3;++i) {
            CHECK(local.available(FireInfusion));
            local.add({FireInfusion,2});
        }
        CHECK(local.element()==Element::Fire && local.chance()==100);
        for (auto k : {FireInfusion,IceInfusion,PoisonInfusion,LightningInfusion}) CHECK(!local.available(k));
        for (auto k : {Damage,Speed,Range,ElementalDamage,ReactionDamage,EffectDuration}) CHECK(local.available(k));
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
        CHECK(p.getMaxHP() == 10 && p.getHealth() == 10 && !p.canApply(Heal));
        p.decreaseHealth(2);
        CHECK(p.apply({Capacity,1}) && p.getMaxHP() == 12 && p.getHealth() == 10);
        CHECK(p.apply({Heal,2}) && p.getHealth() == 12);
        // Isolated display fixtures leave the run and its upgrade draft unchanged.
        for (std::size_t i=0;i<5;++i) {
            auto t=ui.createTower(i%3);
            t->setPosition(144,48);
            if (i) {
                CHECK(t->apply({static_cast<Kind>(FireInfusion+i-1),2}));
                CHECK(t->apply({Damage,2}) && t->apply({Speed,2}) && t->apply({Critical,1}));
                t->combat.kills=123456;
                t->combat.damageHundredths=9876543210LL;
            }
            play.towers.push_back(std::move(t));
            CHECK(play.upgradeUI.inspect({160,70},play.towers));
            capture("stats-model-"+std::to_string(i));
            if (i==1) {
                captureScreenSizes("stats-fire");
                CHECK(play.upgradeUI.inspect({1112,170},play.towers));
                capture("stats-fire-elements");
            }
            play.upgradeUI.closeStats();
            play.towers.clear();
        }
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
        CHECK(ui.prices[0] == 45 && ui.priceLabels[0] == "45");
        CHECK(ui.healthSprites.size() == 6);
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
        CHECK(p.getCoins() == 116);
        w.update(0);
        CHECK(!w.choices() && w.getWaveExists());
        units.front()->setCarrier(true);
        units.front()->update(100);
        for (auto& u : units) u->setAlive(false);
        play.setInputEnabled(false);
        play.update(0.01f);
        CHECK(w.choices() == 2 && p.getCoins() == 138);
        CHECK(play.draft->cards().size() == 3);
        capture("upgrade-cards");
        const auto saved = play.draft->options;
        // Fixed visual fixtures. Restore the actual draw before completing the wave.
        play.mousePos = {648,300};
        play.draft->options = {{Damage,0},{FireInfusion,1},{Income,2}};
        captureScreenSizes("draft-three");
        CHECK(!play.upgradeUI.click({464,300},*play.draft,play.towers));
        CHECK(play.upgradeUI.click({648,300},*play.draft,play.towers));
        CHECK(play.draft->selected() && play.draft->selected()->kind==FireInfusion);
        play.draft->target.reset();
        if (std::getenv("TD_GUI_CAPTURE")) {
            for (int first=0; first<Count; first+=3) {
                play.draft->options.clear();
                for (int k=first; k<std::min(first+3,int(Count)); ++k)
                    play.draft->options.push_back({static_cast<Kind>(k),k%3});
                capture("draft-types-"+std::to_string(first));
            }
        }
        play.draft->options = {{ElementalDamage,2},{EffectDuration,0}};
        capture("draft-two");
        CHECK(!play.upgradeUI.click({648,300},*play.draft,play.towers));
        CHECK(w.choices()==2 && !play.draft->selected());
        play.draft->options = {{Damage,2}};
        capture("draft-one");
        CHECK(!play.upgradeUI.click({260,300},*play.draft,play.towers));
        CHECK(play.upgradeUI.click({648,300},*play.draft,play.towers));
        play.mousePos = {160,70};
        const int originalHit = play.towers[1]->hitHundredths();
        capture("tip-upgrade");
        captureScreenSizes("draft-target");
        CHECK(play.towers[1]->hitHundredths()==originalHit && play.draft->selected());
        play.draft->target.reset();
        play.draft->options = saved;
        auto click = [&](int x, int y) {
            sf::Event e{};
            e.type = sf::Event::MouseButtonPressed;
            const auto pixel = game.window.mapCoordsToPixel(sf::Vector2f(sf::Vector2i(x,y)));
            e.mouseButton = {sf::Mouse::Left,pixel.x,pixel.y};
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
                auto& chosen = **std::find_if(play.towers.begin(),play.towers.end(),
                    [&](auto& t) { return play.draft->eligible(*t); });
                int old = chosen.local()[card.kind];
                const auto point = chosen.getPosition();
                click(static_cast<int>(point.x)+12,static_cast<int>(point.y)+12);
                CHECK(chosen.local()[card.kind] > old);
            }
            CHECK(w.choices() == before-1);
        }
        CHECK(w.secondsUntilWave() == 30 && !play.draft->active());
        play.mousePos = {160,70};
        click(160,70);
        CHECK(play.upgradeUI.inspecting());
        capture("upgrade-stats");
        click(160,70);
        CHECK(!play.upgradeUI.inspecting());
        click(160,70);
        CHECK(play.upgradeUI.inspecting());
        click(65,70);
        CHECK(play.upgradeUI.inspecting());
        click(160,70);
        CHECK(play.upgradeUI.inspecting());
        click(1012,170);
        CHECK(play.upgradeUI.tab==UpgradeUI::Tab::Combat);
        capture("stats-combat");
        click(1112,170);
        CHECK(play.upgradeUI.tab==UpgradeUI::Tab::Elements);
        capture("stats-elements");
        click(1212,170);
        CHECK(play.upgradeUI.tab==UpgradeUI::Tab::Upgrades);
        capture("stats-upgrades");
        click(1233,224);
        CHECK(play.upgradeUI.page==1);
        capture("stats-page-two");
        click(1120,224);
        CHECK(play.upgradeUI.page==0);
        click(910,170);
        CHECK(play.upgradeUI.tab==UpgradeUI::Tab::Attributes);
        click(1248,67);
        CHECK(!play.upgradeUI.inspecting());
        while (p.apply({Capacity,2})) {}
        while (p.apply({Discount,2})) {}
        CHECK(p.getMaxHP() == hpLimit && p.price(50) == 30 && p.price(1) == minimumPrice);
        p.decreaseHealth(3);
        ui.update(play.towers);
        CHECK(ui.healthSprites.size() == (hpLimit+1)/2);
        for (const auto& heart : ui.healthSprites) {
            auto b = heart.getGlobalBounds();
            CHECK(b.left>=153 && b.left+b.width<=271 &&
                              b.top>=0 && b.top+b.height<=GameplayUI::barHeight);
        }
        CHECK(ui.healthSprites.back().getTextureRect()==game.textureManager.getUIAtlas()[Sheet::General].at("empty").rect);
        play.showGlobals = true;
        capture("upgrade-globals");
        auto& fresh = start();
        CHECK(fresh.player->getMaxHP() == balance::profiles[1].hp && fresh.player->getHealth() == balance::profiles[1].hp);
        CHECK(fresh.player->price(50) == 50 && fresh.waveManager->choices() == 0);
    }

    void displayTest() {
        auto& display = game.display;
        const auto native = sf::VideoMode::getDesktopMode();
        const auto file = fs::current_path()/("display-test-"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count())+".cfg");
        CHECK(!fs::exists(file));
        display.file = file;
        game.applyTransition({Screen::Options});
        auto& menu = dynamic_cast<OptionsState&>(*game.activeState);
        auto checkWindow = [&](DisplayMode mode) {
            CHECK(display.settings().mode == mode && game.window.isOpen());
            auto size = game.window.getSize();
            std::cout << "mode " << static_cast<int>(mode) << " " << size.x << "x" << size.y << std::endl;
            CHECK(size.x == display.settings().resolution.width && size.y == display.settings().resolution.height);
            CHECK(game.window.getView().getSize() == sf::Vector2f(1296,720));
            auto pixel = game.window.mapCoordsToPixel({700,620});
            CHECK(menu.controls[16].contains(game.window.mapPixelToCoords(pixel)));
            game.render();
        };
        checkWindow(DisplayMode::Borderless);
        CHECK(game.window.getSize() == sf::Vector2u(native.width,native.height));
        menu.change(1,-1);
        menu.change(3,1);
        menu.change(4,1);
        menu.activate({700,620});
        CHECK(display.confirming() && !fs::exists(file));
        CHECK(display.secondsLeft() > 0 && display.secondsLeft() <= 15);
        checkWindow(DisplayMode::Windowed);
        menu.activate({430,400});
        CHECK(!display.confirming() && fs::exists(file));
        const auto kept = display.settings();
        CHECK(kept.limit == 30 && kept.vsync);
        CHECK(Display(game.window,file).confirmed == kept);
        if (display.resolutions().size() > 1) {
            menu.change(2,1);
            menu.activate({700,620});
            CHECK(display.confirming() && display.settings().resolution != kept.resolution);
            checkWindow(DisplayMode::Windowed);
            CHECK(Display(game.window,file).confirmed == kept);
            sf::Clock wait;
            while (display.confirming() && wait.getElapsedTime().asSeconds() < 18) {
                sf::Event e{};
                while (game.window.pollEvent(e)) {}
                menu.setInputEnabled(false);
                menu.update(0.f);
                game.render();
                sf::sleep(sf::milliseconds(80));
            }
            CHECK(wait.getElapsedTime().asSeconds() >= 14.8f);
            CHECK(!display.confirming() && display.settings() == kept);
            checkWindow(DisplayMode::Windowed);
        }
        menu.activate({200,620});
        CHECK(menu.draft == display.defaults());
        menu.change(1,1);
        menu.activate({700,620});
        CHECK(display.confirming());
        checkWindow(DisplayMode::Fullscreen);
        menu.activate({850,400});
        const auto& modes = display.resolutions();
        auto smaller = std::find_if(modes.begin(),modes.end(),[&](sf::VideoMode mode) {
            return mode.width < native.width && mode.height < native.height && mode.width*9 == mode.height*16;
        });
        if (smaller != modes.end()) {
            menu.draft = {DisplayMode::Fullscreen,*smaller,false,60};
            menu.activate({700,620});
            CHECK(display.confirming() && sf::VideoMode::getDesktopMode() == *smaller);
            checkWindow(DisplayMode::Fullscreen);
            menu.activate({850,400});
            CHECK(sf::VideoMode::getDesktopMode() == native);
        }
        CHECK(display.settings() == kept);
        checkWindow(DisplayMode::Windowed);
        menu.activate({200,620});
        menu.activate({700,620});
        menu.activate({430,400});
        checkWindow(DisplayMode::Borderless);
        for (unsigned limit : Display::limits) {
            menu.change(4,1);
            menu.activate({700,620});
            CHECK(!display.confirming() && display.settings().limit == limit);
        }
        CHECK(Display(game.window,file).confirmed == display.defaults());
        std::ofstream(file) << "9 0 0 1 77";
        CHECK(Display(game.window,file).confirmed == display.defaults());
        fs::remove(file);
    }

    void feedbackMenu() {
        auto& play = start();
        const auto file = fs::temp_directory_path() /
            ("td-feedback-" + std::to_string(std::random_device{}()) + ".cfg");
        play.preferences = file;
        auto& labels = play.damageText;
        labels.setEnabled(true);
        auto& waves = *play.waveManager;
        waves.startNewWave();
        auto& enemy = *waves.enemies.front();
        enemy.setHealth(3);
        enemy.takeHit(105,DamageKind::Poison);
        enemy.takeHit(750,DamageKind::Critical);
        enemy.takeHit(100);
        CHECK(labels.cursor == 2);
        CHECK(labels.pool[0].text.getString() == "1.05");
        CHECK(labels.pool[1].text.getString() == "1.95!");
        CHECK(labels.pool[1].text.getCharacterSize() > labels.pool[0].text.getCharacterSize());
        const auto y = labels.pool[0].text.getPosition().y;
        labels.update(.5f);
        CHECK(labels.pool[0].text.getPosition().y < y && labels.pool[0].text.getFillColor().a < 255);
        labels.update(.4f);
        CHECK(labels.pool[0].age >= labels.lifetime);
        auto* slots = labels.pool.data();
        for (int i=0; i<5000; ++i) labels.report({250,250},100,DamageKind::Standard);
        CHECK(labels.pool.size() == labels.limit && slots == labels.pool.data());
        labels.setEnabled(false);
        labels.updateEffects(1.f);
        for (const auto& b : labels.bursts) CHECK(!b.region);
        const auto next = labels.nextBurst;
        labels.reaction({400,300},Reaction::Overload);
        CHECK(labels.bursts[next].radius == balance::reactions::radius);
        CHECK(labels.cursor==0);
        labels.updateEffects(1.f);
        labels.setEnabled(true);
        labels.reaction({400,300},Reaction::Overload);
        CHECK(labels.pool[0].text.getString()=="OVERLOAD!");
        labels.setEnabled(false);
        labels.setEnabled(true);
        int x = 320;
        for (auto kind : {DamageKind::Standard,DamageKind::Critical,DamageKind::Poison,
                          DamageKind::Explosion,DamageKind::Structure}) {
            labels.report({static_cast<float>(x),310},1250,kind);
            x += 160;
        }
        CHECK(labels.pool[4].text.getFillColor() == sf::Color(255,69,69));
        auto capture = [&](const char* path) {
            if (!std::getenv("TD_GUI_CAPTURE")) return;
            sf::RenderTexture target;
            CHECK(target.create(1296,720));
            target.clear();
            play.render(&target);
            target.display();
            CHECK(target.getTexture().copyToImage().saveToFile(path));
        };
        capture("damage.png");
        if (std::getenv("TD_GUI_CAPTURE")) {
            sf::RenderTexture sheet;
            CHECK(sheet.create(1056,480));
            sheet.clear({60,53,58});
            sheet.setView(sf::View(sf::FloatRect(0,0,528,240)));
            const auto savedPosition = enemy.getPosition();
            FloatingDamageText fx(game.textureManager.getFont());
            fx.setEnabled(false);
            for (std::size_t i=0;i<3;++i) {
                auto tower = play.gameplayUI->createTower(i);
                tower->setPosition(20+float(i)*155,16);
                tower->sprite.setRotation(90);
                enemy.setPosition(tower->getPosition()+sf::Vector2f(120,0));
                tower->fire(enemy);
                tower->projectile->update(.075f);
                sf::VertexArray storage;
                SpriteBatch batch(sheet,storage);
                tower->render(batch);
                tower->drawEffects(batch);
            }
            enemy.setPosition(savedPosition);
            int column = 0;
            for (auto reaction : {Reaction::Shatter,Reaction::ToxicExplosion,Reaction::Superconduct,
                                  Reaction::Overload,Reaction::ThermalShock,Reaction::ToxicChain,Reaction::FrostVenom})
                fx.reaction({42+74.f*float(column++),90},reaction);
            fx.detonate({112,193},balance::trap(TrapKind::Mine).radius);
            fx.report({260,169},100,DamageKind::Critical);
            fx.report({400,169},100,DamageKind::Standard);
            fx.updateEffects(.04f);
            fx.drawEffects(sheet,game.textureManager.getWorldAtlas());
            sheet.display();
            CHECK(sheet.getTexture().copyToImage().saveToFile("world-effects.png"));
        }
        auto click = [&](float px, float py) {
            sf::Event event{};
            event.type = sf::Event::MouseButtonPressed;
            const auto point = game.window.mapCoordsToPixel({px,py});
            event.mouseButton = {sf::Mouse::Left,point.x,point.y};
            play.handleInput(event);
        };
        click(100,20);
        CHECK(play.paused);
        play.update(5.f);
        CHECK(labels.pool[0].age == 0 && enemy.getPathProgress() == 0);
        CHECK(labels.bursts[(next+1)%labels.bursts.size()].age == 0);
        capture("paused.png");
        captureScreenSizes("pause");
        click(648,330);
        CHECK(!labels.enabled());
        labels.report({0,0},300,DamageKind::Explosion);
        CHECK(labels.cursor == 0 && labels.pool[0].age >= labels.lifetime);
        {
            GameState restored(&game.window,&game.textureManager,&game.soundManager,game.progression,file);
            CHECK(!restored.damageText.enabled());
        }
        fs::remove(file);
        click(450,410);
        CHECK(game.soundManager.getSound("Cancel").getVolume() == 95.f);
        click(840,410);
        CHECK(game.soundManager.getSound("Cancel").getVolume() == 100.f);
        waves.enemies.clear();
        waves.intermission = 15;
        play.update(20.f);
        CHECK(waves.intermission == 15);
        click(648,256);
        CHECK(!play.paused);
        play.simulateFrame(1);
        CHECK(waves.intermission < 14.1);
        click(100,20);
        click(648,485);
        CHECK(play.transition().screen == Screen::Menu);
    }

    void uiAtlas() {
        auto& assets=game.textureManager;
        const auto& atlas=assets.getUIAtlas();
        CHECK(&atlas==&assets.getUIAtlas());
        std::size_t total=0;
        for (int i=0;i<10;++i) {
            const auto& sheet=atlas[Sheet(i)];
            CHECK(!sheet.texture().isSmooth() && !sheet.texture().isRepeated());
            const auto image=sheet.texture().copyToImage();
            CHECK(image.getPixel(0,0).a<8);
            for (const auto& [name,region] : sheet.entries()) {
                CHECK(sheet.sprite(name).getTexture()==&sheet.texture());
                const auto& b=region.rect;
                bool visible=false;
                for (int y=0;y<b.height && !visible;y+=3)
                    for (int x=0;x<b.width && !visible;x+=3)
                        visible=image.getPixel(unsigned(x+b.left),unsigned(y+b.top)).a>127;
                CHECK(visible);
                ++total;
            }
        }
        CHECK(total==271);
        ui::Scroll scroll;
        scroll.move(99,10,5);
        CHECK(scroll.first==5);
        scroll.move(-20,10,5);
        CHECK(scroll.first==0);
        CHECK(ui::Canvas::sliderValue({0,0,100,20},50)==.5f);
        CHECK(ui::Canvas::sliderValue({0,0,100,20},200)==1.f);
        auto key=[&](sf::Keyboard::Key code) {
            sf::Event e{};
            e.type=sf::Event::KeyPressed;
            e.key.code=code;
            game.dispatchEvent(e,true);
            e.type=sf::Event::KeyReleased;
            game.dispatchEvent(e,true);
        };
        auto* original=game.activeState.get();
        key(sf::Keyboard::F8);
#ifdef TD_UI_PLAYGROUND
        CHECK(game.playground);
        const auto capture=[&](unsigned width,unsigned height,const std::string& tag) {
            sf::RenderTexture target;
            CHECK(target.create(width,height));
            Display::fitView(target);
            game.playground->render(target);
            target.display();
            const auto image=target.getTexture().copyToImage();
            CHECK(image.getPixel(width/2,45)!=sf::Color::Transparent);
            if (std::getenv("TD_GUI_CAPTURE")) CHECK(image.saveToFile("ui-"+tag+".png"));
        };
        capture(1296,720,"controls");
        capture(1024,768,"1024");
        capture(1920,1080,"1920");
        if (sf::Texture::getMaximumSize()>=2560) capture(2560,1440,"2560");
        const auto pixel=game.window.mapCoordsToPixel({510.f,535.f});
        sf::Event move{};
        move.type=sf::Event::MouseMoved;
        move.mouseMove={pixel.x,pixel.y};
        game.dispatchEvent(move,true);
        capture(1296,720,"tooltip");
        key(sf::Keyboard::Num2);
        capture(1296,720,"rewards");
        key(sf::Keyboard::Num3);
        for (int i=0;i<10;++i) {
            capture(1296,720,"atlas-"+std::to_string(i+1));
            key(sf::Keyboard::Right);
        }
        key(sf::Keyboard::Num4);
        capture(1296,720,"style");
        key(sf::Keyboard::Num1);
        for (int i=0;i<5;++i) key(sf::Keyboard::Tab);
        key(sf::Keyboard::Enter);
        capture(1296,720,"modal");
        key(sf::Keyboard::Escape);
        CHECK(game.playground);
        key(sf::Keyboard::F8);
        CHECK(!game.playground);
#endif
        CHECK(original==game.activeState.get());
    }

    void gui() {
        feedbackMenu();
        sf::RenderTexture target;
        auto capture = [&](const std::string& name) {
            target.clear();
            game.activeState->render(&target);
            target.display();
            if (std::getenv("TD_GUI_CAPTURE"))
                CHECK(target.getTexture().copyToImage().saveToFile(name+".png"));
        };
        for (auto size : screenSizes) {
            if (size.x>sf::Texture::getMaximumSize()) continue;
            CHECK(target.create(size.x,size.y));
            Display::fitView(target);
            game.applyTransition({Screen::Gameplay});
            auto& play = dynamic_cast<GameState&>(*game.activeState);
            for (auto* control : {&play.difficulty,&play.reroll,&play.startButton,&play.back}) {
                CHECK(!control->isPressed());
            }
            const auto mapped = [&](sf::Vector2f p) {
                return target.mapPixelToCoords(target.mapCoordsToPixel(p));
            };
            CHECK(play.difficulty.contains(mapped({450,600})));
            CHECK(play.reroll.contains(mapped({700,600})));
            CHECK(play.startButton.contains(mapped({1090,600})));
            CHECK(play.back.contains(mapped({200,600})));
            CHECK(!play.startButton.contains(mapped({200,600})));
            capture("preview-"+std::to_string(size.x));
            play.reroll.update(mapped({700,600}),false);
            CHECK(play.reroll.isHovered());
            play.reroll.update(mapped({700,600}),true);
            CHECK(play.reroll.isPressed());
            play.startButton.setEnabled(false);
            CHECK(!play.startButton.contains(mapped({1090,600})));
            sf::Event back{};
            back.type = sf::Event::MouseButtonPressed;
            const auto pixel = game.window.mapCoordsToPixel(sf::Vector2f(sf::Vector2i(200,600)));
            back.mouseButton = {sf::Mouse::Left,pixel.x,pixel.y};
            play.handleInput(back);
            CHECK(play.transition().screen == Screen::Menu);
            game.applyTransition(play.transition());
            game.applyTransition({Screen::Gameplay});
            auto& selected = dynamic_cast<GameState&>(*game.activeState);
            const auto route = selected.map->waypoints();
            const auto startPixel = game.window.mapCoordsToPixel({1000,610});
            sf::Event startClick{};
            startClick.type = sf::Event::MouseButtonPressed;
            startClick.mouseButton = {sf::Mouse::Left,startPixel.x,startPixel.y};
            selected.handleInput(startClick);
            CHECK(!selected.preview && selected.map->waypoints()==route);
            CHECK(!selected.waveManager->getWaveExists() && selected.towers.empty());
            capture("construction-"+std::to_string(size.x));
            auto& hud = *selected.gameplayUI;
            const auto tip = [&](std::size_t slot,const std::string& tag) {
                const auto box = hud.itemBox(slot);
                hud.mousePos = mapped({box.left+box.width/2,box.top+40});
                capture("tip-"+tag+"-"+std::to_string(size.x));
            };
            tip(0,"tower");
            tip(2,"cannon");
            CHECK(hud.waveButton.contains(mapped({1165,646})));
            CHECK(!hud.waveButton.contains(mapped({1146,674})));
            CHECK(hud.slotCount()==balance::towers.size());
            for (std::size_t i=0; i<hud.slotCount(); ++i)
                CHECK(!hud.slotItem(i).trap && hud.slotItem(i).id==i);
            const int initialGold = selected.player->getCoins();
            hud.mousePos = mapped({648,660});
            hud.mouseLeftPressedLastFrame = true;
            hud.mouseLeftPressed = false;
            hud.update(selected.towers);
            CHECK(!hud.placingTrap && hud.selection==1 && hud.paid==125);
            hud.mousePos = mapped({196,606});
            hud.update(selected.towers);
            CHECK(hud.trapTab && !hud.placing() && selected.player->getCoins()==initialGold);
            selected.player->decreaseHealth(1);
            selected.player->increaseScore(123456789);
            selected.player->decreaseCoins(400);
            hud.mousePos = mapped({196,606});
            hud.mouseLeftPressedLastFrame = true;
            hud.mouseLeftPressed = false;
            hud.update(selected.towers);
            CHECK(hud.trapTab && hud.slotCount()==balance::traps.size());
            for (std::size_t i=0; i<balance::traps.size(); ++i) {
                CHECK(hud.slotItem(i).trap && hud.slotItem(i).id==i);
                const auto area = hud.itemBox(i);
                CHECK(area.contains(mapped({area.left+50,area.top+50})));
                CHECK(!area.intersects(hud.waveButton));
                if (i) CHECK(!area.intersects(hud.itemBox(i-1)));
            }
            capture("hud-traps-"+std::to_string(size.x));
            tip(0,"slow");
            tip(5,"freeze");
            hud.mousePos = mapped({978,660});
            hud.update(selected.towers);
            CHECK(hud.selection==5 && hud.paid==0 && !hud.canBuy());
            capture("hud-shortfall-"+std::to_string(size.x));
            hud.cancelPurchase();
            CHECK(selected.player->getCoins()==100);
            hud.mousePos = mapped({1165,646});
            hud.mouseLeftPressedLastFrame = false;
            hud.mouseLeftPressed = true;
            hud.checkWaveButton();
            CHECK(selected.waveManager->getWaveNumber()==1);
            hud.checkWaveButton();
            CHECK(selected.waveManager->getWaveNumber()==1);
            capture("hud-wave-"+std::to_string(size.x));
            game.applyTransition({Screen::Menu});
        }
        for (auto size : screenSizes) {
            if (size.x>sf::Texture::getMaximumSize()) continue;
            CHECK(target.create(size.x,size.y));
            Display::fitView(target);
            capture("main-menu-"+std::to_string(size.x));
        }
        capture("main-menu");
        const auto mouse = [&](sf::Event::EventType type,float y) {
            const auto p=game.window.mapCoordsToPixel({648.f,y});
            sf::Event e{};
            e.type=type;
            if (type==sf::Event::MouseMoved) e.mouseMove={p.x,p.y};
            else e.mouseButton={sf::Mouse::Left,p.x,p.y};
            game.activeState->handleInput(e);
        };
        mouse(sf::Event::MouseMoved,311);
        capture("main-menu-hover");
        mouse(sf::Event::MouseButtonPressed,311);
        capture("main-menu-pressed");
        mouse(sf::Event::MouseButtonReleased,384);
        CHECK(game.activeState->transition().screen==Screen::Stay);
        sf::Event key{};
        key.type=sf::Event::KeyPressed;
        key.key.code=sf::Keyboard::Down;
        game.activeState->handleInput(key);
        key.key.code=sf::Keyboard::Enter;
        game.activeState->handleInput(key);
        CHECK(game.activeState->transition().screen==Screen::Gameplay);
        const auto choose = [&](float y, Screen expected) {
            game.applyTransition({Screen::Menu});
            mouse(sf::Event::MouseButtonPressed,y);
            CHECK(game.activeState->transition().screen==Screen::Stay);
            mouse(sf::Event::MouseButtonReleased,y);
            CHECK(game.activeState->transition().screen==expected);
        };
        choose(311,Screen::Gameplay);
        choose(384,Screen::PowerUps);
        game.applyTransition(game.activeState->transition());
        auto clickPower = [&](int x,int y) {
            sf::Event event{};
            event.type = sf::Event::MouseButtonPressed;
            const auto pixel = game.window.mapCoordsToPixel({float(x),float(y)});
            event.mouseButton = {sf::Mouse::Left,pixel.x,pixel.y};
            game.activeState->handleInput(event);
        };
        auto& profile = game.progression;
        clickPower(1040,195);
        CHECK(!profile.levels.invested());
        profile.balance = profile.earned = 30;
        clickPower(1040,195);
        clickPower(1040,195);
        clickPower(1040,290);
        CHECK(profile.balance==26 && profile.levels.values[0]==2);
        const auto powerTab = [&](sf::Keyboard::Key code) {
            sf::Event event{};
            event.type=sf::Event::KeyPressed;
            event.key.code=code;
            game.activeState->handleInput(event);
        };
        powerTab(sf::Keyboard::Num1);
        capture("power-ups");
        captureScreenSizes("meta-offense");
        const auto levels = profile.levels;
        const auto balanceBefore = profile.balance;
        profile.balance = 0;
        profile.levels.values[0] = meta::powers[0].limit;
        capture("meta-limit");
        clickPower(1040,290);
        CHECK(!profile.balance && profile.levels.values[1]==levels.values[1]);
        profile.balance=balanceBefore;
        clickPower(1040,195);
        CHECK(profile.balance==balanceBefore && profile.levels.values[0]==meta::powers[0].limit);
        profile.levels = levels;
        clickPower(510,130);
        capture("meta-defense");
        clickPower(780,130);
        capture("meta-economy");
        powerTab(sf::Keyboard::Num4);
        clickPower(1040,195);
        CHECK(profile.balance==25 && profile.levels.bonus(meta::Power::Element)==3);
        capture("power-elements");
        clickPower(1020,650);
        powerTab(sf::Keyboard::Num2);
        capture("power-confirm");
        captureScreenSizes("meta-reset");
        clickPower(1040,195);
        CHECK(profile.balance==25);
        sf::Event dismiss{};
        dismiss.type=sf::Event::KeyPressed;
        dismiss.key.code=sf::Keyboard::Escape;
        game.activeState->handleInput(dismiss);
        clickPower(800,408);
        CHECK(profile.balance==25 && game.activeState->transition().screen==Screen::Stay);
        clickPower(1020,650);
        clickPower(520,408);
        CHECK(profile.balance==25);
        clickPower(1020,650);
        clickPower(800,408);
        CHECK(profile.balance==30 && profile.levels.invested()==0);
        clickPower(1040,195);
        CHECK(profile.levels.bonus(meta::Power::Element)==3);
        powerTab(sf::Keyboard::Num2);
        clickPower(1040,195);
        CHECK(profile.levels.bonus(meta::Power::Health)==1);
        powerTab(sf::Keyboard::Num3);
        clickPower(1040,195);
        CHECK(profile.levels.bonus(meta::Power::Gold)==10);
        powerTab(sf::Keyboard::Num1);
        clickPower(1040,195);
        CHECK(profile.levels.bonus(meta::Power::Damage)==2);
        clickPower(1020,650);
        clickPower(800,408);
        CHECK(profile.balance==30 && profile.levels.invested()==0);
        clickPower(198,650);
        CHECK(game.activeState->transition().screen==Screen::Menu);
        choose(530,Screen::HighScores);
        choose(603,Screen::Exit);
        choose(457,Screen::Options);
        game.applyTransition(game.activeState->transition());
        auto& options = dynamic_cast<OptionsState&>(*game.activeState);
        CHECK(options.controls[0].contains({525,151}));
        CHECK(options.controls[2].contains({1140,151}));
        CHECK(options.controls[17].contains({1100,625}));
        if (std::getenv("TD_GUI_CAPTURE")) {
            for (auto size : screenSizes) {
                if (size.x>sf::Texture::getMaximumSize()) continue;
                CHECK(target.create(size.x,size.y));
                Display::fitView(target);
                capture("options-"+std::to_string(size.x));
            }
        }
        capture("options");
        const auto initial=options.draft;
        options.activate({797,424});
        CHECK(options.draft.vsync!=initial.vsync);
        options.activate({797,424});
        CHECK(options.draft==initial);
        const float initialVolume=options.volume;
        sf::Event drag{};
        drag.type=sf::Event::MouseButtonPressed;
        auto p=game.window.mapCoordsToPixel({570,151});
        drag.mouseButton={sf::Mouse::Left,p.x,p.y};
        options.handleInput(drag);
        CHECK(options.volume==0);
        drag.type=sf::Event::MouseMoved;
        p=game.window.mapCoordsToPixel({832,151});
        drag.mouseMove={p.x,p.y};
        options.handleInput(drag);
        CHECK(options.volume==50);
        drag.type=sf::Event::MouseButtonReleased;
        p=game.window.mapCoordsToPixel({1190,151});
        drag.mouseButton={sf::Mouse::Left,p.x,p.y};
        options.handleInput(drag);
        CHECK(options.volume==100 && !options.dragging);
        game.soundManager.setVolume(initialVolume);
        if (std::getenv("TD_GUI_CAPTURE")) {
            game.display.pending=true;
            game.display.timer.restart();
            capture("options-confirm");
            game.display.pending=false;
        }
        game.applyTransition({Screen::HighScores});
        auto& board=dynamic_cast<HighScoresState&>(*game.activeState);
        CHECK(board.returnButton.contains({1100,625}));
        capture("leaderboard");
        board.rows.clear();
        capture("leaderboard-empty");
        game.applyTransition({Screen::GameOver, 100, 2, 30, 6, 15});
        CHECK(dynamic_cast<GameOverState&>(*game.activeState).quitButton->contains({650,550}));
        auto& result=dynamic_cast<GameOverState&>(*game.activeState);
        CHECK(result.wave==15 && result.earnedCP==6);
        capture("game-over");
        sf::Event typed{};
        typed.type=sf::Event::TextEntered;
        typed.text.unicode=0x141; // Must not be truncated to ASCII A.
        result.handleInput(typed);
        CHECK(result.playerName.empty());
        for (char ch : std::string("EmberKnight12345!6")) {
            typed.text.unicode=ch;
            result.handleInput(typed);
        }
        CHECK(result.playerName=="EmberKnight12345");
        capture("game-over-name");
        captureScreenSizes("game-over-name");
        auto& run = start();
        CHECK(run.menu.contains({24,24}));
        sf::Event escape{};
        escape.type = sf::Event::KeyPressed;
        escape.key.code = sf::Keyboard::Escape;
        run.handleInput(escape);
        CHECK(run.paused && run.transition().screen==Screen::Stay);
        run.handleInput(escape);
        CHECK(!run.paused && run.transition().screen==Screen::Stay);
        sf::Event menuClick{};
        menuClick.type = sf::Event::MouseButtonPressed;
        const auto menuPixel = game.window.mapCoordsToPixel({60,17});
        menuClick.mouseButton = {sf::Mouse::Left,menuPixel.x,menuPixel.y};
        run.handleInput(menuClick);
        CHECK(run.paused && run.transition().screen==Screen::Stay);
        run.handleInput(escape);
        CHECK(!run.paused && run.transition().screen==Screen::Stay);
        capture("hud");
    }

    void lifecycle() {
        for (int i = 0; i < 3; ++i) {
            auto& play = start();
            CHECK(play.player->getHealth() == balance::profiles[1].hp && play.towers.empty());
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
    if (scenario == "atlas") {
        testAtlas();
        return 0;
    }
    if (scenario == "player") {
        testPlayer();
        return 0;
    }
    // Mute the test process before Game starts its menu music. Individual
    // sound and music volumes remain available for the settings tests.
    sf::Listener::setGlobalVolume(0.f);
    GameTests tests;
    CHECK(sf::Listener::getGlobalVolume()==0.f);
    if (scenario == "ui_atlas") tests.uiAtlas();
    else if (scenario == "display") tests.displayTest();
    else if (scenario == "simulate") tests.simulate();
    else if (scenario == "simulate-max") tests.simulate(true);
    else if (scenario == "simulate-long") tests.simulate(true,true);
    else if (scenario == "upgrades") tests.upgradesTest();
    else if (scenario == "gui") tests.gui();
    else if (scenario == "terrain") tests.terrain();
    else if (scenario == "routes") tests.routes();
    else if (scenario == "progression") tests.progression();
    else if (scenario == "waves") tests.waves();
    else if (scenario == "traps") tests.trapsTest();
    else if (scenario == "combat") tests.combat();
    else if (scenario == "hitboxes") tests.hitboxes();
    else if (scenario == "scores") tests.scores();
    else if (scenario == "lifecycle") tests.lifecycle();
    else throw std::invalid_argument("Unknown scenario");
    CHECK(sf::Listener::getGlobalVolume()==0.f);
    return 0;
} catch (const std::exception& error) {
    std::cerr << "GameTests.cpp " << error.what() << '\n';
    return 1;
}
