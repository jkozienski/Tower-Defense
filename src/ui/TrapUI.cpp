#include "ui/GameplayUI.h"
#include "ui/MenuUI.h"
#include <iomanip>
#include <sstream>

namespace {
const sf::Color gold(255,218,58);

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
    const auto& world = textureManager->getWorldAtlas();
    using enum TrapKind;
    auto tile = [&](const char* name) {
        auto sprite = world.traps.sprite(name);
        sprite.setScale(.15625f,.15625f);
        return sprite;
    };
    auto fence = world.environment.sprite("fence");
    fence.setScale(.2f,.2f);
    fence.setOrigin(fence.getOrigin()-sf::Vector2f(0,55));
    // TrapKind order. Green metal distinguishes venom from physical spikes.
    trapIcons = {tile("bear_open"),fence,tile("spike_down"),tile("spike_cool"),tile("fire_off"),tile("frost_off")};
    trapActive = {tile("bear_trigger"),fence,tile("spike_up"),tile("spike_up"),tile("fire_on"),tile("frost_on")};
    trapCooling = {tile("bear_closed"),fence,tile("spike_cool"),tile("spike_down"),tile("fire_cool"),tile("frost_cool")};
    for (auto* set : {&trapIcons,&trapActive,&trapCooling})
        (*set)[static_cast<std::size_t>(Poison)].setColor({125,255,64});
    trapActive[static_cast<std::size_t>(Barricade)].setColor({255,145,120});
}

sf::FloatRect GameplayUI::tabBox(bool traps) const {
    return {traps ? 134.f : 8.f,tabsTop,124,32};
}

sf::FloatRect GameplayUI::itemBox(std::size_t i) const {
    constexpr float width = 126, step = width+6;
    const float left = (1296.f-width-step*float(slotCount()-1))/2;
    return {left+step*float(i),shopTop+5,width,92};
}

int GameplayUI::itemPrice(Item item) const {
    return item.trap ? player->price(balance::traps[item.id].price) : prices[item.id];
}

void GameplayUI::drawShop(sf::RenderTarget& out) const {
    ui::Canvas c(out,textureManager->getUIAtlas(),font);
    // Short card labels in TrapKind order. Tooltips retain the full names.
    static constexpr std::array trapLabels{"Slow","Barricade","Spike","Poison","Mine","Freeze"};
    static_assert(trapLabels.size()==balance::traps.size());
    for (bool traps : {false,true}) {
        const auto tab = tabBox(traps);
        const auto state = traps==trapTab ? ui::State::Selected :
            tab.contains(mousePos) ? ui::State::Hover : ui::State::Normal;
        c.tab(tab,"",state);
        c.text(tab,traps ? "Traps" : "Towers",14,traps==trapTab ? ui::theme::gold : ui::theme::paper);
    }
    for (std::size_t slot=0; slot<slotCount(); ++slot) {
        const auto item = slotItem(slot);
        const auto [trap,i] = item;
        const auto area = itemBox(slot);
        const bool selected = selection==i && placingTrap==trap;
        const bool available = player->getCoins()+paid>=itemPrice(item);
        const auto color = selected || area.contains(mousePos) ? ui::theme::gold : ui::theme::paper;
        const float mid = area.left+area.width/2;
        c.panel(area,6);
        if (trap) {
            auto icon = trapIcons[i];
            icon.setPosition(mid,area.top+26);
            out.draw(icon);
        } else out.draw(menuTowers[i]);
        c.text({area.left+5,area.top+46,area.width-10,20},
               trap ? trapLabels[i] : Tower::art[i].name,14,color);
        c.icon({Sheet::General,"coin"},{mid-28,area.top+65,21,21});
        c.text({mid-5,area.top+65,42,21},trap ? sf::String(std::to_string(itemPrice(item))) : priceLabels[i],
               14,available ? ui::theme::gold : ui::theme::bad,true);
        if (selected || area.contains(mousePos))
            c.icon({Sheet::Hud,selected ? (available ? "valid" : "invalid") : "corners"},
                   {mid-24,area.top+2,48,48});
    }
}

void GameplayUI::drawTraps(sf::RenderTarget& out) const {
    const auto& field = waveManager->traps;
    for (std::size_t i=1;i+1<map->waypoints().size();++i) {
        if (!field.at(i)) continue;
        const auto& t = *field.at(i);
        const auto area = field.cell(i);
        const auto id = static_cast<std::size_t>(t.kind);
        const bool closed = t.kind == TrapKind::Slow && t.flash > 0 && t.flash < .12f;
        const bool cooling = t.cooldown > 0 && t.flash <= 0 && !t.hp;
        auto sprite = (closed || cooling ? trapCooling : t.flash > 0 ? trapActive : trapIcons)[id];
        const auto center = map->roadPosition(map->cumulativeDistances()[i]);
        sprite.setPosition(std::round(center.x),std::round(center.y));
        if (cooling) sprite.setColor(sprite.getColor()*sf::Color(165,165,165,220));
        if (i==inspectedTrap) box(out,area,{255,226,58,150});
        out.draw(sprite);
        if (cooling) {
            const float ready = 1.f-t.cooldown/balance::trap(t.kind).cooldown;
            box(out,{area.left+6,area.top+42,36,3},{40,26,29});
            box(out,{area.left+7,area.top+43,std::round(34*ready),1},gold);
        }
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
    ui::Canvas c(out,textureManager->getUIAtlas(),font);
    for (std::size_t slot=0; slot<slotCount(); ++slot) {
        if (inspectedTrap || !itemBox(slot).contains(mousePos)) continue;
        const auto [trap,i] = slotItem(slot);
        const auto box = itemBox(slot);
        const float x = std::clamp(box.left+box.width/2-212.f,8.f,864.f);
        const float bottom = tabsTop-8;
        const float y = bottom-(trap ? 210.f : 276.f);
        c.panel({x,y,424,bottom-y},12);
        auto icon = trap ? trapIcons[i] : menuTowers[i];
        icon.setPosition(x+50,y+(trap ? 41.f : 64.f));
        out.draw(icon);
        const int price = itemPrice({trap,i});
        c.text({x+92,y+12,310,34},trap ? balance::traps[i].name : Tower::art[i].name,20,ui::theme::gold,true);
        c.icon({Sheet::Combat,"gold"},{x+92,y+44,27,27});
        c.text({x+124,y+42,274,31},std::to_string(price)+" gold",16,
               price>player->getCoins()+paid ? ui::theme::bad : ui::theme::gold,true);
        auto row = [&](int n, const char* symbol,const std::string& str) {
            const float top = y+103+31.f*float(n);
            c.icon({Sheet::Combat,symbol},{x+24,top,29,29});
            c.text({x+62,top,338,29},str,15,ui::theme::paper,true);
        };
        if (trap) {
            const auto& spec = balance::traps[i];
            c.text({x+18,y+72,388,28},"Place on an open road tile",14,ui::theme::muted);
            row(0,spec.hp ? "health" : spec.damage ? "damage" : "movement",description(i,waveManager->traps));
            if (spec.hp) {
                row(1,"armor","Blocks enemies until destroyed");
                row(2,"range","No entry, exit or occupied tile");
            } else {
                row(1,"cooldown",spec.cooldown>0 ? "Cooldown  "+decimal(spec.cooldown)+" s" :
                    static_cast<TrapKind>(i)==TrapKind::Mine ? "Single use" : "Continuous effect");
                row(2,"speed","Lifetime  "+std::to_string(spec.waves)+(spec.waves==1 ? " wave" : " waves"));
            }
        } else {
            const auto& spec = balance::towers[i];
            const auto& m = player->globals();
            c.text({x+18,y+72,388,28},"Fires at one enemy in range",14,ui::theme::muted);
            row(0,"damage","Damage  "+decimal(float(spec.damage)*m.factor(upgrades::Damage)));
            row(1,"speed","Attack speed  "+decimal(1000.f*m.factor(upgrades::Speed)/float(spec.delayMs))+"/s");
            row(2,"range","Range  "+decimal(float(spec.radius)*m.factor(upgrades::Range))+" px");
            row(3,"critical","Critical chance  "+std::to_string(m[upgrades::Critical])+"%");
            row(4,"critical_damage","Critical damage  "+std::to_string(100*upgrades::criticalMultiplier+
                m.permanent.bonus(meta::Power::CriticalDamage))+"%");
        }
        return;
    }
    if (!inspectedTrap || !waveManager->traps.at(inspectedTrap)) return;
    const auto& t = *waveManager->traps.at(inspectedTrap);
    const auto id = static_cast<std::size_t>(t.kind);
    const auto& spec = balance::trap(t.kind);
    const auto area = infoBox(inspectedTrap);
    c.panel(area,18);
    const float x=area.left, y=area.top;
    auto icon = trapIcons[id];
    icon.setPosition(x+54,y+41);
    out.draw(icon);
    c.text({x+88,y+18,380,42},spec.name,22,ui::theme::gold);
    c.icon({Sheet::General,"close"},{x+481,y+17,36,36});
    c.text({x+22,y+66,496,32},description(id,waveManager->traps),16);
    c.divider({x+80,y+101,380,14});
    auto row = [&](int n,const char* symbol,const std::string& str) {
        const float top=y+118+37.f*float(n);
        c.icon({Sheet::Combat,symbol},{x+42,top,32,32});
        c.text({x+90,top,418,32},str,16,ui::theme::paper,true);
    };
    if (spec.hp) {
        const auto maxHP=waveManager->traps.barrierHP();
        row(0,"health","HP "+std::to_string(t.hp)+" / "+std::to_string(maxHP));
        row(1,"armor","Damage absorbed  "+std::to_string(maxHP-t.hp));
        row(2,"attack","Hits blocked  "+std::to_string(t.triggers));
        row(3,"cooldown","Next hit in "+decimal(t.cooldown)+" s");
        c.progress({x+40,y+270,460,32},float(t.hp)/float(maxHP));
    } else {
        row(0,"cooldown",t.cooldown>0 ? "Cooldown  "+decimal(t.cooldown)+" s" : "Ready");
        row(1,"speed","Waves left  "+std::to_string(t.wavesLeft)+" / "+std::to_string(spec.waves));
        row(2,"movement",std::string(t.kind==TrapKind::Slow ? "Slowed  " : t.kind==TrapKind::Freeze ? "Frozen  " : "Triggers  ")+std::to_string(t.triggers));
        row(3,"damage","Damage  "+decimal(float(t.combat.damageHundredths)/100.f));
        row(4,"kills","Kills "+std::to_string(t.combat.kills)+"     Gold "+std::to_string(t.combat.coins));
    }
}
