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

void towerFrame(sf::RenderTarget& out,const ui::Canvas& c,ui::Box b) {
    c.panel(b,28);
    sf::RectangleShape inset({b.width-24,b.height-24});
    inset.setPosition(b.left+12,b.top+12);
    inset.setOutlineThickness(3);
    inset.setOutlineColor({116,73,42});
    inset.setFillColor({37,26,21,210});
    out.draw(inset);
    inset.setFillColor(sf::Color::Transparent);
    inset.setOutlineThickness(-2);
    inset.setOutlineColor({28,17,12});
    out.draw(inset);
}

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
        renderStats(out,*towers[*inspected],*inspected,cursor);
        return;
    }
    if (dismissed && dismissed->contains(cursor)) return;
    for (const auto& t : towers) {
        if (!t->footprint().contains(cursor)) continue;
        const auto& m = t->local();
        ui::Canvas c(out,assets.getUIAtlas(),font);
        const float left = cursor.x<648 ? 810.f : 24.f;
        towerFrame(out,c,{left,70,462,436});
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
constexpr float top=42, width=428, height=542;
const ui::Box closeBox{384,10,34,34}, prevBox{252,164,42,38}, nextBox{364,164,42,38};
constexpr std::array tabs{"Attributes","Combat","Elements","Upgrades"};
ui::Box tabBox(std::size_t i) { return {14+100.f*float(i),108,100,42}; }
float panelLeft(const Tower& tower) { return tower.footprint().left<624 ? 848.f : 20.f; }

std::string damageTotal(std::int64_t n) {
    auto result=std::to_string(n/100);
    if (n%100) result+=(n%100<10 ? ".0" : ".")+std::to_string(n%100);
    return result;
}

std::string compact(float value) {
    auto result=number(value);
    if (result.ends_with(".00")) result.resize(result.size()-3);
    return result;
}

constexpr bool beneficial(float delta,bool lowerBetter) {
    return lowerBetter ? delta<0 : delta>0;
}
static_assert(beneficial(-.1f,true) && !beneficial(.1f,true));
static_assert(beneficial(1,false) && !beneficial(-1,false));

struct Attribute {
    ui::Icon icon;
    const char* name;
    std::string value;
    float delta;
    const char* unit;
    bool lowerBetter=false;
};

auto attributes(const Tower& t) {
    const auto& m=t.local();
    const float hit=float(t.hitHundredths())/100;
    const float base=hit/m.factor(Damage);
    const float interval=t.interval(), initial=t.fireInterval.asSeconds();
    const float dps=hit/interval*(1.f+float(m[Critical]*(t.criticalPercent()-100))/10000.f);
    return std::array{
        Attribute{{Sheet::Combat,"damage"},"Damage",damageTotal(t.hitHundredths()),hit-base,""},
        Attribute{{Sheet::Combat,"speed"},"Attack Speed",number(interval)+" s",interval-initial," s",true},
        Attribute{{Sheet::Combat,"power"},"DPS",number(dps),dps-base/initial,""},
        Attribute{{Sheet::Combat,"range"},"Range",compact(t.radius())+" px",t.radius()-t.radius()/m.factor(Range)," px"},
        Attribute{{Sheet::Combat,"critical"},"Critical Chance",std::to_string(m[Critical])+"%",float(m[Critical]),"%"}
    };
}

struct Pair { Element a,b; const char* name; Reaction reaction; };
constexpr Pair pairs[]{
    {Element::Fire,Element::Ice,"Thermal Shock",Reaction::ThermalShock},
    {Element::Fire,Element::Poison,"Toxic Explosion",Reaction::ToxicExplosion},
    {Element::Fire,Element::Lightning,"Overload",Reaction::Overload},
    {Element::Ice,Element::Lightning,"Superconduct",Reaction::Superconduct},
    {Element::Poison,Element::Lightning,"Toxic Chain",Reaction::ToxicChain},
    {Element::Ice,Element::Poison,"Frost Venom",Reaction::FrostVenom}
};
ui::Icon elementIcon(Element e) {
    constexpr const char* ids[]{"mastery","fire_icon","ice_icon","poison_icon","lightning_icon"};
    return {Sheet::Elements,ids[static_cast<unsigned>(e)]};
}
std::string effect(Reaction r,const Modifiers& m) {
    using namespace balance::reactions;
    const double power=m.factor(ReactionDamage);
    auto percent=[&](double factor) { return "+"+compact(float(factor*100*power))+"%"; };
    switch (r) {
    case Reaction::ThermalShock: return percent(thermal)+" DMG";
    case Reaction::ToxicExplosion: return "+"+compact(float(toxicHp*power))+" AoE";
    case Reaction::Overload: return percent(overload)+" AoE";
    case Reaction::Superconduct: return percent(physicalBonus)+" Phys";
    case Reaction::ToxicChain: return "Up to "+std::to_string(chainTargets)+" foes";
    case Reaction::FrostVenom: return percent(venomBonus)+" DoT";
    default: return {};
    }
}
}

bool UpgradeUI::inspect(sf::Vector2f pos,const UpgradeDraft::Towers& towers) {
    if (inspected && *inspected<towers.size()) {
        const auto& tower=*towers[*inspected];
        if (tower.footprint().contains(pos)) {
            dismissed=tower.footprint();
            closeStats();
            return true;
        }
        const auto p=pos-sf::Vector2f(panelLeft(tower),top);
        if (ui::Box(0,0,width,height).contains(p)) {
            if (closeBox.contains(p)) {
                closeStats();
                return true;
            }
            for (std::size_t i=0;i<tabs.size();++i)
                if (tabBox(i).contains(p)) tab=static_cast<Tab>(i);
            if (tab==Tab::Upgrades) {
                if (prevBox.contains(p) && page) --page;
                if (nextBox.contains(p) && (page+1)*pageSize<tower.upgradesTaken().size()) ++page;
            }
            return true;
        }
    }
    closeStats();
    for (std::size_t i=0;i<towers.size();++i) {
        if (!towers[i]->footprint().contains(pos)) continue;
        dismissed.reset();
        inspected=i;
        return true;
    }
    return false;
}

void UpgradeUI::renderStats(sf::RenderTarget& out,const Tower& tower,std::size_t index,sf::Vector2f cursor) const {
    const float left=panelLeft(tower);
    ui::Canvas c(out,assets.getUIAtlas(),font);
    auto box=[&](ui::Box b) { b.left+=left; b.top+=top; return b; };
    auto rule=[&](float y,bool strong=true) {
        sf::RectangleShape line({width-42,strong ? 2.f : 1.f});
        line.setPosition(left+21,top+y);
        line.setFillColor(strong ? sf::Color(181,133,81) : sf::Color(94,68,51));
        out.draw(line);
    };
    towerFrame(out,c,{left,top,width,height});
    const auto& m=tower.local();
    const auto element=m.element();
    const auto& stats=tower.stats();
    auto sprite=assets.getWorldAtlas().towers.sprite(tower.appearance().icon);
    sprite.setScale(.25f,.25f);
    sprite.setPosition(left+70,top+95);
    out.draw(sprite);
    c.text(box({118,22,263,39}),std::string(tower.appearance().name)+" Tower",23,gold,true);
    c.text(box({119,65,112,29}),"Element",15,ui::theme::paper,true);
    constexpr const char* names[]{"None","Fire","Ice","Poison","Lightning"};
    if (element!=Element::None) c.icon(elementIcon(element),box({226,59,39,39}));
    c.text(box({265,64,140,30}),names[static_cast<unsigned>(element)],16,art::tint(element),true);
    c.icon({Sheet::General,"close"},box(closeBox),box(closeBox).contains(cursor) ? gold : ui::theme::paper);
    for (std::size_t i=0;i<tabs.size();++i) {
        const auto area=box(tabBox(i));
        const bool active=static_cast<std::size_t>(tab)==i;
        c.tab(area,"",active ? ui::State::Selected : area.contains(cursor) ? ui::State::Hover : ui::State::Normal);
        c.text({area.left+5,area.top+4,area.width-10,34},tabs[i],13,active ? gold : ui::theme::paper);
    }
    rule(150);
    auto row=[&](float y,ui::Icon icon,const std::string& title,const std::string& value,
                 const std::string& delta="",sf::Color color=ui::theme::paper) {
        c.icon(icon,box({25,y+1,26,26}));
        c.text(box({57,y,169,29}),title,14,ui::theme::paper,true);
        c.text(box({228,y,delta.empty() ? 175.f : 85.f,29}),value,14,ui::theme::paper,true);
        c.text(box({313,y,95,29}),delta,13,color,true);
    };
    auto metric=[&](float y,ui::Icon icon,const char* name,std::string value) {
        row(y,icon,name,value);
        rule(y+32,false);
    };
    if (tab==Tab::Attributes) {
        float y=156;
        for (const auto& a : attributes(tower)) {
            const bool positive=a.delta>0;
            const auto delta=std::abs(a.delta)<.005f ? "" :
                std::string(positive ? "(+" : "(")+compact(a.delta)+a.unit+")";
            row(y,a.icon,a.name,a.value,delta,beneficial(a.delta,a.lowerBetter) ? ui::theme::good : ui::theme::bad);
            rule(y+29,false);
            y+=30;
        }
        rule(307);
        row(311,{Sheet::Combat,"kills"},"Kills",std::to_string(stats.kills));
        rule(341,false);
        row(344,{Sheet::General,"chart"},"Total Damage",damageTotal(stats.damageHundredths));
    } else if (tab==Tab::Combat) {
        metric(163,{Sheet::Combat,"kills"},"Kills",std::to_string(stats.kills));
        metric(202,{Sheet::General,"chart"},"Total Damage",damageTotal(stats.damageHundredths));
        metric(241,{Sheet::Combat,"projectile"},"Shots Fired",std::to_string(stats.shots));
        metric(280,{Sheet::Combat,"critical"},"Critical Hits",std::to_string(stats.criticalHits));
        metric(319,{Sheet::Combat,"critical_damage"},"Crit Damage",std::to_string(tower.criticalPercent())+"%");
        metric(358,{Sheet::Combat,"gold"},"Coins Earned",std::to_string(stats.coins));
        metric(397,{Sheet::General,"coin"},"Kill Reward","+"+std::to_string(m[Bounty])+"%");
        metric(436,{Sheet::General,"flag"},"Waves Survived",std::to_string(tower.wavesSurvived()));
        c.text(box({20,480,388,34}),"Tower "+std::to_string(index+1)+"   Built for wave "+std::to_string(tower.builtForWave()),14,gold);
        return;
    } else if (tab==Tab::Elements) {
        metric(156,elementIcon(element),"Trigger Chance",std::to_string(m.chance())+"%");
        metric(192,{Sheet::Elements,"mastery"},"Element DMG",damageTotal(stats.elementalHundredths));
        metric(228,{Sheet::Elements,"reaction"},"Reactions",std::to_string(stats.reactions));
        metric(264,{Sheet::Combat,"damage"},"Reaction DMG",damageTotal(stats.reactionHundredths));
        c.text(box({20,302,388,34}),"Element +"+std::to_string(m[ElementalDamage])+"%    Reaction +"+std::to_string(m[ReactionDamage])+"%",14,ui::theme::good);
        c.text(box({20,337,388,30}),"Duration +"+std::to_string(m[EffectDuration])+"%",14,ui::theme::good);
    } else {
        const auto& cards=tower.upgradesTaken();
        c.text(box({25,165,220,36}),"Upgrades ("+std::to_string(cards.size())+")",17,gold,true);
        if (cards.empty()) c.text(box({20,262,388,42}),"No upgrades yet",16);
        const auto pages=(cards.size()+pageSize-1)/pageSize;
        if (pages>1) {
            if (page) c.icon({Sheet::Tabs,"prev"},box(prevBox));
            if (page+1<pages) c.icon({Sheet::Tabs,"next"},box(nextBox));
            c.text(box({294,165,70,36}),std::to_string(page+1)+"/"+std::to_string(pages),14);
        }
        for (std::size_t i=page*pageSize;i<std::min(cards.size(),(page+1)*pageSize);++i) {
            const auto& item=cards[i];
            const auto k=item.card.kind;
            const float y=220+96.f*float(i%pageSize);
            c.icon(info[k].icon,box({24,y,52,52}));
            c.text(box({82,y,221,28}),definitions[k].name,15,gold,true);
            c.text(box({82,y+29,220,26}),tiers[item.card.rarity],14,colors[item.card.rarity],true);
            c.text(box({301,y,105,48}),"+"+std::to_string(item.amount)+(k==Critical || (k>=FireInfusion && k<=LightningInfusion) ? " pp" : "%"),15,ui::theme::good);
            rule(y+70,false);
        }
        return;
    }
    rule(378);
    c.text(box({25,384,377,33}),"Elemental Reactions",18,gold,true);
    rule(418,false);
    if (element==Element::None)
        c.text(box({25,439,378,40}),"Infuse this tower to unlock reactions",14,ui::theme::muted);
    float y=421;
    for (const auto& pair : pairs) {
        if (pair.a!=element && pair.b!=element) continue;
        c.icon(elementIcon(element),box({22,y,29,29}));
        c.text(box({51,y,18,29}),"+",13);
        c.icon(elementIcon(pair.a==element ? pair.b : pair.a),box({69,y,29,29}));
        c.text(box({102,y,174,29}),pair.name,13,ui::theme::paper,true);
        c.text(box({277,y,130,29}),effect(pair.reaction,m),13,
               pair.reaction==Reaction::ToxicChain ? ui::theme::paper : ui::theme::good);
        y+=33;
    }
}
