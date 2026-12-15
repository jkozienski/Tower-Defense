#include "ui/GameplayUI.h"
#include "ui/MenuUI.h"
#include <iomanip>
#include <sstream>

namespace {
const sf::Color gold(255,218,58);
constexpr std::array names{"Green","Blue","Red"};
std::string decimal(float n) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(2) << n;
    return s.str();
}
void box(sf::RenderTarget& out, sf::FloatRect area, sf::Color color) {
    sf::RectangleShape rect({area.width,area.height});
    rect.setPosition(area.left,area.top);
    rect.setFillColor(color);
    out.draw(rect);
}
void center(sf::RenderTarget& out, const sf::Font& font, const std::string& str,
            float x, float y, unsigned size, sf::Color color, float width) {
    sf::Text text(str,font,size);
    text.setFillColor(color);
    auto b = text.getLocalBounds();
    while (b.width > width && size>8) {
        text.setCharacterSize(--size);
        b = text.getLocalBounds();
    }
    text.setPosition(std::round(x-b.left-b.width/2),std::round(y-b.top-b.height/2));
    out.draw(text);
}
std::string description(std::size_t id, const TrapField& field) {
    const auto& s = balance::traps[id];
    switch (static_cast<TrapKind>(id)) {
    case TrapKind::Slow: return "Slows on tile by "+std::to_string(std::lround(100*field.slow()))+"%";
    case TrapKind::Barricade: return "Blocks the lane   "+std::to_string(field.barrierHP())+" HP";
    case TrapKind::Spike: return "Pierces one target   "+decimal(float(s.damage)*field.strength())+" DMG";
    case TrapKind::Poison: return decimal(float(s.damage)*field.strength())+" DMG every "+decimal(balance::poisonPeriod)+"s for "+decimal(s.duration)+"s";
    case TrapKind::Mine: return "Once   "+decimal(float(s.damage)*field.strength())+" DMG in "+std::to_string(static_cast<int>(s.radius))+" px";
    case TrapKind::Freeze: return "Stops one target for "+decimal(s.duration*field.strength())+"s";
    default: return "";
    }
}
}

void GameplayUI::initTrapIcons() {
    // Twelve pixel designs, nearest-neighbour at the native 48 px tile size.
    static constexpr const char* art[][12] = {
        {"............","...######...","..#bbbbbb#..",".#bwwbbbbc#.",".#bbbbccbc#.",".#ccccccbc#.",".#bbcccccc#.",".#bbbcwwcc#.",".#bbbbbccc#.","..#cccccc#..","...######...","............"},
        {"..##.##.##..",".#og#og#og#.",".#oo#oo#oo#.","############","#goooooooog#","############",".#oo#oo#oo#.","############","#goooooooog#","############",".#oo#oo#oo#.",".###.##.###."},
        {"............","..#..#..#...","..w..w..w...",".#ws#ws#ws#.",".#ss#ss#ss#.","############","..#..#..#...",".#w##w##w##.",".#ws#ws#ws#.","#swsswsswss#","############","............"},
        {"....##......","...#gg#..##.","....##..#l#.","..##.....#..",".#ll#..##...","..##..#gl#..","...#######..",".##llgggll#.","#ggggldddgg#","#dllgggggld#",".#dddddddd#.","..########.."},
        {"............",".....##..g..","....#oo#g...",".##.####.##.","..##ssss##..",".#ss####ss#.",".#s#rrrr#s#.","##s#rggr#s##",".#s#rrrr#s#.",".#ss####ss#.","..########..","............"},
        {".....##.....","....#ww#....","...#wbbw#...","..#wbbbcw#..",".#wbbbbccw#.","#wwwwwwwwww#","#cbbbwbbbcc#",".#cbbwbbcc#.",".#ccbwbbcc#.","..#ccwbcc#..","..#ccwcc#...","...#####...."}
    };
    for (std::size_t i=0; i<trapIcons.size(); ++i) {
        sf::Image image;
        image.create(48,48,sf::Color::Transparent);
        for (unsigned y=0;y<48;++y) for (unsigned x=0;x<48;++x) {
            sf::Color c;
            switch (art[i][y/4][x/4]) {
            case '#': c={39,26,28}; break;
            case 'w': c={240,254,255}; break;
            case 'b': c={88,204,255}; break;
            case 'c': c={38,105,182}; break;
            case 's': c={138,149,157}; break;
            case 'g': c=gold; break;
            case 'r': c={233,55,43}; break;
            case 'l': c={171,244,52}; break;
            case 'd': c={46,120,23}; break;
            case 'o': c={184,102,45}; break;
            default: continue;
            }
            image.setPixel(x,y,c);
        }
        if (!trapIcons[i].loadFromImage(image)) throw std::runtime_error("Trap texture unavailable");
    }
}

constexpr float shopX = 316.f;
sf::FloatRect GameplayUI::itemBox(std::size_t i) const {
    return {shopX+107.f*static_cast<float>(i%3),577.f+64.f*static_cast<float>(i/3),104,trapTab ? 61.f : 125.f};
}

int GameplayUI::itemPrice(std::size_t i) const {
    return trapTab ? player->price(balance::traps[i].price) : prices[i];
}

void GameplayUI::drawShop(sf::RenderTarget& out) const {
    for (int i=0; i<2; ++i) {
        const float x = shopX+161.f*static_cast<float>(i);
        const bool active = trapTab == (i==1);
        box(out,{x,539,157,34},active ? sf::Color(161,110,73) : sf::Color(62,37,29));
        center(out,font,i ? "TRAPS" : "TOWERS",x+79,556,18,active ? gold : sf::Color::White,146);
    }
    for (std::size_t i=0; i<(trapTab ? trapIcons.size() : menuTowers.size()); ++i) {
        const auto area = itemBox(i);
        const auto x=area.left, y=area.top;
        box(out,area,selection==i || area.contains(mousePos) ? sf::Color(124,79,51) : sf::Color(66,40,31,239));
        sf::Sprite coin(textureManager->getTexture("Coin"));
        if (trapTab) {
            sf::Sprite icon(trapIcons[i]);
            icon.setScale(.75f,.75f);
            icon.setPosition(x+5,y+2);
            out.draw(icon);
            coin.setPosition(x+43,y+13);
            center(out,font,std::to_string(itemPrice(i)),x+79,y+20,14,gold,42);
            center(out,font,balance::traps[i].name,x+52,y+48,12,sf::Color::White,100);
        } else {
            out.draw(menuTowers[i]);
            center(out,font,names[i],x+52,y+87,15,sf::Color::White,100);
            coin.setPosition(x+19,y+103);
            out.draw(turretCostText[i]);
        }
        out.draw(coin);
    }
}

void GameplayUI::drawTraps(sf::RenderTarget& out) const {
    const auto& field = waveManager->traps;
    for (std::size_t i=1;i+1<map->waypoints().size();++i) {
        if (!field.at(i)) continue;
        const auto& t = *field.at(i);
        const auto area = field.cell(i);
        sf::Sprite sprite(trapIcons[static_cast<std::size_t>(t.kind)]);
        sprite.setPosition(area.left,area.top);
        if (t.cooldown>0 && !t.hp) sprite.setColor({180,180,180,195});
        if (i==inspectedTrap) box(out,area,{255,226,58,150});
        out.draw(sprite);
        if (t.hp) {
            box(out,{area.left,area.top-6,48,6},{42,20,20});
            box(out,{area.left+1,area.top-5,46.f*static_cast<float>(t.hp)/static_cast<float>(field.barrierHP()),4},{255,169,50});
        }
    }
}

sf::FloatRect GameplayUI::infoBox(std::size_t i) const {
    return {map->waypoints()[i].x<648 ? 700.f : 56.f,120,540,326};
}

bool GameplayUI::inspectTrap(sf::Vector2f pos) {
    if (inspectedTrap && infoBox(inspectedTrap).contains(pos)) {
        const auto area = infoBox(inspectedTrap);
        if (pos.x>area.left+480 && pos.y<area.top+54) closeTrap();
        return true;
    }
    auto& field = waveManager->traps;
    const auto i = field.indexAt(pos);
    if (!i || !field.at(i)) { closeTrap(); return false; }
    inspectedTrap = inspectedTrap == i ? 0 : i;
    return true;
}

void GameplayUI::drawInfo(sf::RenderTarget& out) const {
    auto panel = [&](sf::FloatRect area) {
        drawWoodPanel(out,textureManager->getTexture("GameStateBG"),area,gold);
        box(out,{area.left+10,area.top+10,area.width-20,area.height-20},{46,25,18,224});
    };
    for (std::size_t i=0; i<(trapTab ? trapIcons.size() : menuTowers.size()); ++i) {
        if (!itemBox(i).contains(mousePos)) continue;
        panel({208,362,548,156});
        std::string title, effect, detail;
        if (trapTab) {
            const auto& s = balance::traps[i];
            title = s.name;
            effect = description(i,waveManager->traps);
            detail = s.cooldown>0 ? "Cooldown "+decimal(s.cooldown)+"s" :
                     s.hp ? "No entry, exit or occupied tile" : "Road only";
            if (s.waves) detail += "   " + std::to_string(s.waves) + (s.waves==1 ? " wave" : " waves");
        } else {
            const auto& s = balance::towers[i];
            title = std::string(names[i])+" Tower";
            effect = "DMG "+decimal(float(s.damage)*player->globals().factor(upgrades::Damage))+"   Range "+decimal(float(s.radius)*player->globals().factor(upgrades::Range))+" px   "+
                     decimal(1000.f*player->globals().factor(upgrades::Speed)/static_cast<float>(s.delayMs))+"/s";
            detail = "Fires at one enemy in range";
        }
        center(out,font,title+"   "+std::to_string(itemPrice(i))+" coins",482,400,20,gold,508);
        center(out,font,effect,482,444,17,sf::Color::White,510);
        center(out,font,detail,482,484,16,sf::Color::White,510);
        return;
    }
    if (!inspectedTrap || !waveManager->traps.at(inspectedTrap)) return;
    const auto& t = *waveManager->traps.at(inspectedTrap);
    const auto& s = balance::trap(t.kind);
    const auto area = infoBox(inspectedTrap);
    panel(area);
    const float x=area.left+270;
    auto row = [&](const std::string& str, float y) {
        center(out,font,str,x,area.top+y,17,sf::Color::White,496);
    };
    center(out,font,s.name,x,area.top+44,24,gold,410);
    center(out,font,"X",x+235,area.top+34,19,gold,40);
    row(description(static_cast<std::size_t>(t.kind),waveManager->traps),87);
    if (s.hp) {
        row("HP "+std::to_string(t.hp)+" / "+std::to_string(waveManager->traps.barrierHP()),137);
        row("Damage absorbed   "+std::to_string(waveManager->traps.barrierHP()-t.hp),184);
        row("Hits blocked   "+std::to_string(t.triggers),230);
        row("Next hit in "+decimal(t.cooldown)+"s",277);
    } else {
        row(t.cooldown>0 ? "Cooldown   "+decimal(t.cooldown)+"s" : "Ready",126);
        row("Waves left   "+std::to_string(t.wavesLeft)+" / "+std::to_string(s.waves),158);
        row(std::string(t.kind==TrapKind::Slow ? "Slowed   " : t.kind==TrapKind::Freeze ? "Frozen   " : "Triggers   ")+std::to_string(t.triggers),193);
        row("Damage   "+decimal(static_cast<float>(t.combat.damageHundredths)/100.f),230);
        row("Kills "+std::to_string(t.combat.kills)+"     Coins "+std::to_string(t.combat.coins),277);
    }
}
