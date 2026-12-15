#include "ui/MenuUI.h"
#include "ui/UpgradeUI.h"
#include <iomanip>
#include <sstream>

namespace {
using namespace upgrades;
const sf::Color gold(255,215,49);
const sf::Color colors[] = {{194,194,194},{65,169,255},{203,104,255}};
const char* tiers[] = {"Common","Rare","Epic"};

std::string value(Card card) {
    const std::string sign = card.kind == Discount ? "-" : "+";
    return sign + std::to_string(card.amount()) +
           (card.kind == Heal || card.kind == Capacity ? " HP" : card.kind == Critical ? " pp" : "%");
}
std::string number(float n) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << n;
    return stream.str();
}
}

sf::FloatRect UpgradeUI::cardBox(std::size_t i, std::size_t count) {
    const float left = 648.f - 191.f*static_cast<float>(count);
    return {left+16.f+382.f*static_cast<float>(i),158,350,354};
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
        label(out,"Choose an upgrade",648,78,40,gold);
        label(out,std::to_string(pending)+" remaining",648,124,19);
        for (std::size_t i = 0; i < draft.cards().size(); ++i) {
            const auto card = draft.cards()[i];
            const auto& def = definitions[card.kind];
            const auto box = cardBox(i,draft.cards().size());
            const float x = box.left + box.width/2;
            auto color = colors[card.rarity];
            if (box.contains(cursor)) {
                sf::RectangleShape highlight({box.width+16,box.height+16});
                highlight.setPosition(box.left-8,box.top-8);
                highlight.setFillColor(gold);
                out.draw(highlight);
            }
            drawWoodPanel(out,assets.getTexture("GameStateBG"),box,color);
            label(out,tiers[card.rarity],x,198,23,color);
            sf::Sprite icon(assets.getTexture(def.icon));
            const auto b = icon.getLocalBounds();
            icon.setOrigin(b.width/2,b.height/2);
            const float scale = 80.f/std::max(b.width,b.height);
            icon.setScale(scale,scale);
            icon.setPosition(x,280);
            out.draw(icon);
            label(out,def.name,x,358,24);
            label(out,value(card),x,413,31,gold);
            label(out,card.local() ? "Local" : "Global",x,470,19);
        }
        label(out,"Local: pick a tower     Global: applies now",648,568,19);
        label(out,"HP "+std::to_string(player.getHealth())+"/"+std::to_string(player.getMaxHP())+
              "    Build cost -"+std::to_string(player.globals()[Discount])+
              "%    Wave income +"+std::to_string(player.globals()[Income])+"%",648,630,18,gold);
        return;
    }

    if (draft.selected()) {
        const auto card = *draft.selected();
        drawWoodPanel(out,assets.getTexture("GameStateBG"),{132,548,1032,150},gold);
        label(out,"Choose a highlighted tower",648,590,26);
        label(out,std::string(definitions[card.kind].name)+"  "+value(card),648,652,30,gold);
        for (const auto& t : towers) {
            if (!draft.eligible(*t)) continue;
            const auto box = t->footprint();
            sf::RectangleShape outline({box.width,box.height});
            outline.setPosition(box.left,box.top);
            outline.setFillColor({255,225,0,45});
            outline.setOutlineThickness(3);
            outline.setOutlineColor(box.contains(cursor) ? sf::Color::White : gold);
            out.draw(outline);
        }
    } else {
        label(out,"G - Upgrades",1144,23,16,gold);
    }

    const float x = cursor.x < 648 ? 956.f : 340.f;
    if (globals && !draft.active()) {
        const auto& g = player.globals();
        drawWoodPanel(out,assets.getTexture("GameStateBG"),{x-270,124,540,270},gold);
        label(out,"Global upgrades",x,168,26,gold);
        label(out,"HP  "+std::to_string(player.getHealth())+" / "+std::to_string(player.getMaxHP())+
              "   Max +"+std::to_string(player.getMaxHP()-player.getStartingHP()),x,226,20);
        label(out,"Build cost  -"+std::to_string(g[Discount])+"%",x,281,20);
        label(out,"Wave income  +"+std::to_string(g[Income])+"%",x,336,20);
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
        drawWoodPanel(out,assets.getTexture("GameStateBG"),{x-270,115,540,312},gold);
        label(out,"Tower stats",x,155,25,gold);
        auto row = [&](Kind kind, float y, const std::string& stat) {
            label(out,std::string(definitions[kind].name)+"  "+stat+"  +"+
                  std::to_string(m[kind])+"%",x,y,18);
        };
        row(Damage,205,number(static_cast<float>(t->hitHundredths())/100));
        row(Speed,248,number(1.f/t->interval())+"/s");
        row(Range,291,number(t->radius()));
        row(Critical,334,"");
        row(Bounty,377,"");
        break;
    }
}

namespace {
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
        const sf::Vector2f p = pos - sf::Vector2f(panelLeft(tower),52);
        if (sf::FloatRect(0,0,584,644).contains(p)) {
            if (sf::FloatRect(524,6,54,54).contains(p)) closeStats();
            else if (sf::FloatRect(394,452,48,44).contains(p) && page) --page;
            else if (sf::FloatRect(510,452,48,44).contains(p) &&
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
    constexpr float top = 52;
    drawWoodPanel(out,assets.getTexture("GameStateBG"),{left,top,584,644},gold);
    auto block = [&](float y, float height) {
        sf::RectangleShape bg({552,height});
        bg.setPosition(left+16,top+y);
        bg.setFillColor({53,31,23,238});
        out.draw(bg);
    };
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
    const auto* texture = tower.sprite.getTexture();
    const char* name = texture == &assets.getTexture("TurretLVL1") ? "Green Tower" :
                       texture == &assets.getTexture("TurretLVL2") ? "Blue Tower" : "Red Tower";
    sf::Sprite icon(*texture);
    icon.setPosition(left+20,top+10);
    out.draw(icon);
    line(name,80,25,22,gold);
    line("Tower " + std::to_string(index+1) + "   Built for wave " + std::to_string(tower.builtForWave()),80,52,14);
    line("X",540,32,24);
    block(72,166);
    line("Attributes",30,93,18,gold);
    const float damage = static_cast<float>(tower.hitHundredths())/100.f;
    const float rate = 1.f/tower.interval();
    const int chance = tower.local()[Critical];
    auto attribute = [&](const char* title, float y, const std::string& stat) {
        line(title,30,y);
        line(stat,552,y,16,sf::Color::White,true);
    };
    attribute("Damage",121,number(damage));
    attribute("Attack speed",147,number(rate)+"/s");
    attribute("DPS",171,number(damage*rate*(1.f+static_cast<float>(chance*(criticalMultiplier-1))/100.f)));
    attribute("Range",195,number(tower.radius())+" px");
    attribute("Critical chance",219,std::to_string(chance)+"%");
    block(248,196);
    line("Combat Statistics",30,269,18,gold);
    const auto& stats = tower.stats();
    auto counter = [&](const char* title, const std::string& stat, float x, float y, sf::Color color) {
        line(title,x,y,15,{245,210,171});
        line(stat,x,y+23,19,color,false,248);
    };
    counter("Kills",std::to_string(stats.kills),30,298,sf::Color::White);
    counter("Total Damage",damageTotal(stats.damageHundredths),308,298,{255,150,95});
    counter("Shots Fired",std::to_string(stats.shots),30,350,sf::Color::White);
    counter("Critical Hits",std::to_string(stats.criticalHits),308,350,gold);
    counter("Coins Earned",std::to_string(stats.coins),30,402,gold);
    counter("Waves Survived",std::to_string(tower.wavesSurvived()),308,402,sf::Color::White);
    block(454,174);
    const auto& cards = tower.upgradesTaken();
    line("Upgrades ("+std::to_string(cards.size())+")",30,475,18,gold);
    if (cards.empty()) line("No upgrades yet",30,522,16,colors[0]);
    if (cards.size() > pageSize) {
        const auto pages = (cards.size()+pageSize-1)/pageSize;
        if (page) line("<",407,475,20,gold);
        label(out,std::to_string(page+1)+"/"+std::to_string(pages),left+476,top+475,14);
        if (page+1 < pages) line(">",526,475,20,gold);
    }
    for (std::size_t i=page*pageSize; i<std::min(cards.size(),(page+1)*pageSize); ++i) {
        const auto& item = cards[i];
        const auto kind = item.card.kind;
        const auto color = colors[item.card.rarity];
        const float y = 520+static_cast<float>(i%pageSize)*40;
        sf::RectangleShape stripe({4,26});
        stripe.setPosition(left+30,top+y-13);
        stripe.setFillColor(color);
        out.draw(stripe);
        line(definitions[kind].name,44,y,16);
        line(tiers[item.card.rarity],286,y,14,color);
        line("+"+std::to_string(item.amount)+(kind == Critical ? " pp" : "%"),552,y,16,color,true);
    }
}
