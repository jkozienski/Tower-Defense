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

void UpgradeUI::panel(sf::RenderTarget& out, sf::FloatRect box, sf::Color border) const {
    sf::RectangleShape frame({box.width,box.height});
    frame.setPosition(box.left,box.top);
    frame.setFillColor(border);
    frame.setOutlineThickness(4);
    frame.setOutlineColor({30,18,16});
    out.draw(frame);
    // Tile a strip of the existing wooden HUD without stretching the grain.
    auto& texture = assets.getTexture("GameStateBG");
    for (int y = 6; y < static_cast<int>(box.height)-6; y += 144) {
        const int h = std::min(144,static_cast<int>(box.height)-6-y);
        sf::Sprite wood(texture,{0,540,static_cast<int>(box.width)-12,h});
        wood.setPosition(box.left+6,box.top+static_cast<float>(y));
        out.draw(wood);
    }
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
            if (tower->sprite.getGlobalBounds().contains(pos)) return draft.assign(*tower);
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
            panel(out,box,color);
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
        panel(out,{132,548,1032,150},gold);
        label(out,"Choose a highlighted tower",648,590,26);
        label(out,std::string(definitions[card.kind].name)+"  "+value(card),648,652,30,gold);
        for (const auto& t : towers) {
            if (!draft.eligible(*t)) continue;
            const auto box = t->sprite.getGlobalBounds();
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
        panel(out,{x-270,124,540,270},gold);
        label(out,"Global upgrades",x,168,26,gold);
        label(out,"HP  "+std::to_string(player.getHealth())+" / "+std::to_string(player.getMaxHP())+
              "   Max +"+std::to_string(player.getMaxHP()-player.getStartingHP()),x,226,20);
        label(out,"Build cost  -"+std::to_string(g[Discount])+"%",x,281,20);
        label(out,"Wave income  +"+std::to_string(g[Income])+"%",x,336,20);
        return;
    }
    for (const auto& t : towers) {
        if (!t->sprite.getGlobalBounds().contains(cursor)) continue;
        const auto& m = t->local();
        panel(out,{x-270,115,540,312},gold);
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
