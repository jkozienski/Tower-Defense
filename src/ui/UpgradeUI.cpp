#include "ui/MenuUI.h"
#include "ui/UpgradeUI.h"
#include <iomanip>
#include "ui/ElementArt.h"
#include <sstream>

namespace {
using namespace upgrades;
const sf::Color gold(255,215,49);
const sf::Color colors[] = {{194,194,194},{65,169,255},{203,104,255}};
const char* tiers[] = {"Common","Rare","Epic"};

struct CardInfo {
    ui::Icon icon;
    const char* effect;
    const char* target;
};

// Indexed by upgrades::Kind. Only presentation lives here, never card amounts.
constexpr CardInfo info[]{
    {{Sheet::Combat,"damage"},"More damage per shot","One tower"},
    {{Sheet::Combat,"speed"},"Fire more often","One tower"},
    {{Sheet::Combat,"range"},"Reach farther targets","One tower"},
    {{Sheet::Combat,"critical"},"More critical hits","One tower"},
    {{Sheet::Combat,"gold"},"More gold per kill","One tower"},
    {{Sheet::Elements,"fire_icon"},"Burn chance on hit","Fire or plain tower"},
    {{Sheet::Elements,"ice_icon"},"Chill chance on hit","Ice or plain tower"},
    {{Sheet::Elements,"poison_icon"},"Poison chance on hit","Poison or plain tower"},
    {{Sheet::Elements,"lightning_icon"},"Chain chance on hit","Lightning or plain tower"},
    {{Sheet::Elements,"mastery"},"Stronger elemental hits","Fire, poison or lightning"},
    {{Sheet::Elements,"reaction"},"Stronger reactions","Infused tower"},
    {{Sheet::Elements,"duration"},"Longer status effects","Infused tower"},
    {{Sheet::Combat,"regen"},"Heal your base","Instant heal"},
    {{Sheet::Combat,"discount"},"Cheaper towers and traps","All towers and traps"},
    {{Sheet::Progression,"income"},"More gold per wave","This run"},
    {{Sheet::Combat,"health"},"Raise max HP and heal","This run"}
};
static_assert(std::size(info)==Count);

std::string value(Card card,const Player& player) {
    const auto kind=card.kind;
    int amount=card.amount();
    if (kind==Heal) amount=std::min(amount,player.getMaxHP()-player.getHealth());
    else if (kind==Capacity) amount=std::min(amount,hpLimit-player.getMaxHP());
    else if (!card.local()) amount=std::min(amount,definitions[kind].cap-player.globals()[kind]);
    const bool chance=kind==Critical || (kind>=FireInfusion && kind<=LightningInfusion);
    return std::string(kind==Discount ? "-" : "+")+std::to_string(amount)+
           (kind==Heal || kind==Capacity ? " HP" : chance ? " pp" : "%");
}
std::string number(float n) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << n;
    return stream.str();
}
}

sf::FloatRect UpgradeUI::cardBox(std::size_t i, std::size_t count) {
    constexpr float step=368.f;
    const float center=648.f+step*(float(i)-(float(count)-1)/2);
    return {center-166,120,332,432};
}

void UpgradeUI::label(sf::RenderTarget& out, const std::string& value, float x, float y,
                      unsigned pixels, sf::Color color) const {
    sf::Text text(value,font,pixels);
    text.setFillColor(color);
    text.setOutlineColor({32,18,13});
    text.setOutlineThickness(2);
    const auto b = text.getLocalBounds();
    text.setPosition(std::round(x-b.left-b.width/2),std::round(y-b.top-b.height/2));
    out.draw(text);
}

bool UpgradeUI::click(sf::Vector2f pos, UpgradeDraft& draft, const UpgradeDraft::Towers& towers) const {
    if (draft.selected()) {
        for (auto& tower : towers)
            if (tower->footprint().contains(pos)) return draft.assign(*tower);
    } else {
        for (std::size_t i = 0; i < draft.cards().size(); ++i)
            if (cardBox(i,draft.cards().size()).contains(pos)) return draft.choose(i);
    }
    return false;
}

void UpgradeUI::render(sf::RenderTarget& out, sf::Vector2f cursor, const UpgradeDraft& draft,
                       const UpgradeDraft::Towers& towers, const Player& player, int pending, bool globals) const {
    using namespace upgrades;
    if (draft.active() && !draft.selected()) {
        sf::RectangleShape shade({1296,720});
        shade.setFillColor({14,10,19,165});
        out.draw(shade);
        ui::Canvas c(out,assets.getUIAtlas(),font);
        c.icon({Sheet::Decor,"banner"},{242,38,812,76});
        c.text({300,43,696,64},"Choose an upgrade",ui::theme::title,gold);
        for (std::size_t i=0; i<draft.cards().size(); ++i) {
            const auto card=draft.cards()[i];
            const auto& detail=info[card.kind];
            const auto box=cardBox(i,draft.cards().size());
            const bool hover=box.contains(cursor);
            const auto rarity=static_cast<ui::Rarity>(card.rarity);
            c.cardFrame(box,rarity,hover ? ui::State::Selected : ui::State::Normal);
            const auto row = [&](float offset,float height) {
                return ui::Box{box.left+26,box.top+offset,box.width-52,height};
            };
            c.text(row(hover ? 47.f : 39.f,34),tiers[card.rarity],19,ui::theme::paper);
            c.icon(detail.icon,row(101,92));
            c.text(row(198,42),definitions[card.kind].name,21,hover ? gold : ui::theme::paper);
            c.text(row(240,48),value(card,player),28,ui::theme::good);
            c.text(row(293,31),detail.effect,15);
            c.icon({Sheet::Cards,"divider"},row(326,24));
            c.text(row(347,32),detail.target,15,ui::theme::rarity[card.rarity]);
        }
        c.text({150,582,996,36},std::to_string(pending)+" remaining    /    Pick a tower for local upgrades",17,gold);
        const auto counter=[&](float x,ui::Icon icon,const std::string& value) {
            c.icon(icon,{x,634,42,42});
            c.text({x+48,633,236,44},value,16,ui::theme::paper,true);
        };
        counter(185,{Sheet::General,"heart"},"HP "+std::to_string(player.getHealth())+"/"+std::to_string(player.getMaxHP()));
        counter(477,{Sheet::Combat,"discount"},"Build cost -"+std::to_string(player.globals()[Discount])+"%");
        counter(813,{Sheet::Progression,"income"},"Wave gold +"+std::to_string(player.globals()[Income])+"%");
        return;
    }

    if (draft.selected()) {
        const auto card=*draft.selected();
        ui::Canvas c(out,assets.getUIAtlas(),font);
        c.icon(info[card.kind].icon,{178,595,96,96});
        c.text({294,586,838,47},"Choose a highlighted tower",24,gold);
        c.text({294,636,838,48},std::string(definitions[card.kind].name)+"  "+value(card,player),
               21,ui::theme::rarity[card.rarity]);
        for (const auto& t : towers) {
            if (!draft.eligible(*t)) continue;
            const auto box=t->footprint();
            c.icon({Sheet::Hud,box.contains(cursor) ? "valid" : "corners"},
                   {box.left-4,box.top-4,box.width+8,box.height+8});
        }
    }

    const float x = cursor.x < 648 ? 956.f : 340.f;
    if (globals && !draft.active()) {
        const auto& g = player.globals();
        ui::Canvas c(out,assets.getUIAtlas(),font);
        c.panel({x-270,124,540,270});
        c.icon({Sheet::Decor,"banner"},{x-260,99,520,66});
        c.text({x-182,109,364,44},"Global upgrades",20,gold);
        const auto row = [&](float y,ui::Icon icon,const char* name,const std::string& value) {
            c.panel({x-246,y,492,60},11);
            c.icon(icon,{x-230,y+10,40,40});
            c.text({x-176,y+8,177,44},name,16,ui::theme::paper,true);
            c.text({x+6,y+8,226,44},value,16,ui::theme::good);
        };
        row(176,{Sheet::General,"heart"},"Health",std::to_string(player.getHealth())+"/"+
            std::to_string(player.getMaxHP())+" (+"+std::to_string(player.getMaxHP()-player.getStartingHP())+")");
        row(244,{Sheet::Combat,"discount"},"Build cost","-"+std::to_string(g[Discount])+"%");
        row(312,{Sheet::Progression,"income"},"Wave income","+"+std::to_string(g[Income])+"%");
        return;
    }
    if (!draft.active() && inspected && *inspected < towers.size()) {
        renderStats(out,*towers[*inspected],*inspected);
        return;
    }
    if (dismissed && dismissed->contains(cursor)) return;
    for (const auto& t : towers) {
        if (!t->footprint().contains(cursor)) continue;
        const auto& m = t->local();
        ui::Canvas c(out,assets.getUIAtlas(),font);
        const float left = cursor.x<648 ? 810.f : 24.f;
        c.panel({left,70,462,436},16);
        const auto& model = t->appearance();
        auto icon = assets.getWorldAtlas().towers.sprite(model.icon);
        icon.setScale(.18f,.18f);
        icon.setPosition(left+56,139);
        out.draw(icon);
        c.text({left+106,85,330,36},std::string(model.name)+" Tower",20,gold,true);
        c.text({left+106,121,330,26},"Built for "+std::to_string(t->getTowerCost())+" gold",14,ui::theme::paper,true);
        auto row = [&](int n,ui::Icon symbol,const std::string& title,const std::string& stat) {
            const float y=156+34.f*float(n);
            c.icon(symbol,{left+23,y,31,31});
            c.text({left+61,y,235,31},title,15,ui::theme::paper,true);
            constexpr Kind attributes[]{Damage,Speed,Range};
            if (n<3 && m[attributes[n]]>0)
                c.text({left+218,y,79,31},"+"+std::to_string(m[attributes[n]])+"%",13,ui::theme::good);
            c.text({left+298,y,143,31},stat,15,gold);
        };
        row(0,{Sheet::Combat,"damage"},"Damage",number(float(t->hitHundredths())/100));
        row(1,{Sheet::Combat,"speed"},"Attack speed",number(1.f/t->interval())+"/s");
        row(2,{Sheet::Combat,"range"},"Range",number(t->radius())+" px");
        row(3,{Sheet::Combat,"critical"},"Critical chance",std::to_string(m[Critical])+"%");
        row(4,{Sheet::Combat,"critical_damage"},"Critical damage",std::to_string(t->criticalPercent())+"%");
        row(5,{Sheet::Combat,"gold"},"Kill reward","+"+std::to_string(m[Bounty])+"%");
        const auto kind=m.infusion();
        if (kind!=Count) {
            constexpr const char* symbols[]{"fire_icon","ice_icon","poison_icon","lightning_icon"};
            constexpr const char* effects[]{"Burn","Chill","Poison","Chain lightning"};
            row(6,{Sheet::Elements,symbols[kind-FireInfusion]},effects[kind-FireInfusion],std::to_string(m.chance())+"%");
        } else row(6,{Sheet::Combat,"power"},"Element","None");
        c.divider({left+70,399,322,14});
        if (draft.selected() && draft.eligible(*t)) {
            const auto card=*draft.selected();
            auto next=m;
            next.add(card);
            const auto stat = [&](const Modifiers& mods) {
                const auto k=card.kind;
                const float ratio=mods.factor(k)/m.factor(k);
                if (k==Damage) return number(float(t->hitHundredths())*ratio/100);
                if (k==Speed) return number(ratio/t->interval())+"/s";
                if (k==Range) return number(t->radius()*ratio)+" px";
                return std::to_string(mods[k])+"%";
            };
            c.text({left+16,413,430,30},definitions[card.kind].name,16,gold);
            c.text({left+16,445,430,36},stat(m)+"  ->  "+stat(next),17,
                   next[card.kind]>=m[card.kind] ? ui::theme::good : ui::theme::bad);
        } else {
            c.text({left+16,415,430,30},std::to_string(t->upgradesTaken().size())+" upgrades",16,gold);
            c.text({left+16,448,430,30},draft.selected() ? "Incompatible upgrade" : "Click for combat details",
                   14,draft.selected() ? ui::theme::bad : ui::theme::paper);
        }
        break;
    }
}

namespace {
constexpr float statsTop = 46;
const sf::FloatRect statsClose{524,6,54,48}, previousPage{394,328,48,38}, nextPage{510,328,48,38};
constexpr float statsHeight = 472;
float panelLeft(const Tower& tower) {
    return tower.footprint().left < 624 ? 676.f : 36.f;
}
std::string damageTotal(std::int64_t n) {
    auto result = std::to_string(n/100);
    if (n%100) result += (n%100 < 10 ? ".0" : ".") + std::to_string(n%100);
    return result;
}
}

bool UpgradeUI::inspect(sf::Vector2f pos, const UpgradeDraft::Towers& towers) {
    if (inspected && *inspected < towers.size()) {
        const auto& tower = *towers[*inspected];
        if (tower.footprint().contains(pos)) {
            dismissed = tower.footprint();
            closeStats();
            return true;
        }
        const sf::Vector2f p = pos - sf::Vector2f(panelLeft(tower),statsTop);
        if (sf::FloatRect(0,0,584,statsHeight).contains(p)) {
            if (statsClose.contains(p)) closeStats();
            else if (previousPage.contains(p) && page) --page;
            else if (nextPage.contains(p) &&
                     (page+1)*pageSize < tower.upgradesTaken().size()) ++page;
            return true;
        }
    }
    closeStats();
    for (std::size_t i=0; i<towers.size(); ++i) {
        if (!towers[i]->footprint().contains(pos)) continue;
        dismissed.reset();
        inspected = i;
        return true;
    }
    return false;
}

void UpgradeUI::renderStats(sf::RenderTarget& out, const Tower& tower, std::size_t index) const {
    const float left = panelLeft(tower);
    constexpr float top = statsTop;
    ui::Canvas c(out,assets.getUIAtlas(),font);
    c.panel({left,top,584,statsHeight},16);
    auto line = [&](const std::string& str, float x, float y, unsigned size = 16,
                    sf::Color color = sf::Color::White, bool right = false, float width = 365.f) {
        sf::Text text(str,font,size);
        text.setFillColor(color);
        auto bounds = text.getLocalBounds();
        while (bounds.width > width && size > 10) {
            text.setCharacterSize(--size);
            bounds = text.getLocalBounds();
        }
        text.setPosition(std::round(left+x-bounds.left-(right ? bounds.width : 0.f)),
                         std::round(top+y-bounds.top-bounds.height/2));
        out.draw(text);
    };
    const auto& model = tower.appearance();
    auto icon = assets.getWorldAtlas().towers.sprite(model.icon);
    icon.setScale(.16f,.16f);
    icon.setPosition(left+44,top+61);
    out.draw(icon);
    line(std::string(model.name)+" Tower",80,25,22,gold);
    line("Tower " + std::to_string(index+1) + "   Built for wave " + std::to_string(tower.builtForWave()),80,52,14);
    c.icon({Sheet::General,"close"},{left+532,top+12,36,36});
    line("Attributes",30,79,17,gold);
    const float damage = static_cast<float>(tower.hitHundredths())/100.f;
    const float rate = 1.f/tower.interval();
    const int chance = tower.local()[Critical];
    auto attribute = [&](const char* title, float x, float y, const std::string& stat) {
        line(title,x,y,15);
        line(stat,x+248,y,15,ui::theme::paper,true,104);
    };
    attribute("Damage",30,105,number(damage));
    attribute("Attack speed",30,128,number(rate)+"/s");
    attribute("DPS",30,151,number(damage*rate*(1.f+static_cast<float>(chance*(tower.criticalPercent()-100))/10000.f)));
    attribute("Range",308,105,number(tower.radius())+" px");
    attribute("Critical chance",308,128,std::to_string(chance)+"%");
    attribute("Crit damage",308,151,std::to_string(tower.criticalPercent())+"%");
    c.icon({Sheet::Combat,"attack"},{left+24,top+166,26,26});
    line("Combat Statistics",56,179,17,gold);
    c.icon({Sheet::Combat,"fire"},{left+280,top+192,24,24});

    const auto& stats = tower.stats();
    auto cell = [&](const std::string& str, float x, float y, sf::Color color = sf::Color::White) {
        line(str,x,y,15,color,false,250);
    };
    const auto& m = tower.local();
    const auto infusion = m.infusion();
    cell(infusion == Count ? "No element" : std::string(definitions[infusion].name)+" "+
         std::to_string(m.chance())+"%",30,204,art::tint(m.element()));
    cell("Element DMG "+damageTotal(stats.elementalHundredths),308,204);
    cell("Reactions "+std::to_string(stats.reactions),30,226);
    cell("Reaction DMG "+damageTotal(stats.reactionHundredths),308,226);
    cell("Kills "+std::to_string(stats.kills),30,248);
    cell("Total Damage "+damageTotal(stats.damageHundredths),308,248,{255,150,95});
    cell("Shots Fired "+std::to_string(stats.shots),30,270);
    cell("Critical Hits "+std::to_string(stats.criticalHits),308,270,gold);
    cell("Coins Earned "+std::to_string(stats.coins),30,292,gold);
    cell("Waves Survived "+std::to_string(tower.wavesSurvived()),308,292);
    line("Bonus DMG +"+std::to_string(m[ElementalDamage])+"%    Reaction +"+
         std::to_string(m[ReactionDamage])+"%    Duration +"+std::to_string(m[EffectDuration])+"%",
         30,314,14,colors[0],false,518);

    const auto& cards = tower.upgradesTaken();
    line("Upgrades ("+std::to_string(cards.size())+")",30,347,18,gold);
    if (cards.empty()) line("No upgrades yet",30,379,16,colors[0]);
    if (cards.size() > pageSize) {
        const auto pages = (cards.size()+pageSize-1)/pageSize;
        if (page) line("<",407,347,20,gold);
        label(out,std::to_string(page+1)+"/"+std::to_string(pages),left+476,top+347,14);
        if (page+1 < pages) line(">",526,347,20,gold);
    }
    for (std::size_t i=page*pageSize; i<std::min(cards.size(),(page+1)*pageSize); ++i) {
        const auto& item = cards[i];
        const auto kind = item.card.kind;
        const auto color = colors[item.card.rarity];
        const float y = 379+static_cast<float>(i%pageSize)*30;
        sf::RectangleShape stripe({4,26});
        stripe.setPosition(left+30,top+y-13);
        stripe.setFillColor(color);
        out.draw(stripe);
        line(definitions[kind].name,44,y,16,sf::Color::White,false,230);
        line(tiers[item.card.rarity],286,y,14,color);
        line("+"+std::to_string(item.amount)+(kind == Critical ? " pp" : "%"),552,y,16,color,true);
    }
}
