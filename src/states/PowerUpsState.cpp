#include "states/PowerUpsState.h"
#include "ui/MenuFrame.h"

namespace {
const sf::Color cyan{116,231,251};
const ui::Box back{110,598,172,62}, reset{885,598,300,62};
const ui::Box cancel{383,378,238,64}, confirm{667,378,246,64};
constexpr const char* tabs[] = {"Offense","Defense","Economy","Elements"};
constexpr const char* emblems[] = {"combat","defense","wealth","magic"};
constexpr ui::Icon icons[]{
    {Sheet::Progression,"damage"}, {Sheet::Progression,"speed"}, {Sheet::Progression,"range"},
    {Sheet::Progression,"critical"}, {Sheet::Progression,"critical_damage"},
    {Sheet::Progression,"health"}, {Sheet::Combat,"regen"}, {Sheet::Combat,"armor"},
    {Sheet::Progression,"spike"}, {Sheet::General,"coins"}, {Sheet::Progression,"reward"},
    {Sheet::Progression,"income"}, {Sheet::Progression,"discount"},
    {Sheet::Progression,"fire"}, {Sheet::Elements,"duration"}, {Sheet::Elements,"reaction"},
    {Sheet::Elements,"mastery"}
};
static_assert(std::size(icons)==meta::powers.size());

ui::Box tabBox(int index) { return {110+270.f*float(index),107,266,52}; }
float top(int row) { return 166+85.f*float(row); }
ui::Box buyBox(int row) { return {920,top(row)+10,246,59}; }
}

PowerUpsState::PowerUpsState(sf::RenderWindow* w,TextureManager* textures,SoundManager* sounds,
                             meta::Profile& account) : State(w,textures,sounds),profile(account) {}

void PowerUpsState::handleInput(sf::Event& e) {
    if (!inputEnabled || next.screen!=Screen::Stay) return;
    if (e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Escape) {
        if (confirming) confirming=false;
        else next={Screen::Menu};
        return;
    }
    if (!confirming && e.type==sf::Event::KeyPressed &&
        e.key.code>=sf::Keyboard::Num1 && e.key.code<=sf::Keyboard::Num4) {
        tab=static_cast<meta::Tab>(e.key.code-sf::Keyboard::Num1);
        return;
    }
    if (e.type!=sf::Event::MouseButtonPressed || e.mouseButton.button!=sf::Mouse::Left) return;
    const auto point = window->mapPixelToCoords({e.mouseButton.x,e.mouseButton.y});
    if (confirming) {
        if (confirm.contains(point)) { profile.reset(); confirming=false; }
        else if (cancel.contains(point)) confirming=false;
        return;
    }
    if (back.contains(point)) next={Screen::Menu};
    if (reset.contains(point) && profile.writable() && profile.levels.invested()) confirming=true;
    for (int i=0;i<4;++i)
        if (tabBox(i).contains(point)) tab=static_cast<meta::Tab>(i);
    int row=0;
    for (std::size_t i=0;i<meta::powers.size();++i) {
        if (meta::powers[i].tab!=tab) continue;
        if (buyBox(row++).contains(point) && profile.buy(i))
            soundManager->getSound("TowerBuy").play();
    }
}

void PowerUpsState::render(sf::RenderTarget* target) {
    auto& out = target ? *target : *window;
    ui::Canvas c(out,textureManager->getUIAtlas(),font);
    ui::menuFrame(out,c,"Power Ups","crystal");
    const auto state = [&](ui::Box area,bool enabled=true) {
        if (!enabled) return ui::State::Disabled;
        return confirming || !inputEnabled ? ui::State::Normal : ui::pointerState(area,mousePos);
    };
    for (int i=0; i<4; ++i) {
        const auto area=tabBox(i);
        c.tab(area,tabs[i],int(tab)==i ? ui::State::Selected : state(area));
        c.icon({Sheet::Progression,emblems[i]},{area.left+29,area.top+7,38,38});
        c.text({area.left+218,area.top+12,32,28},std::to_string(i+1),14,
               int(tab)==i ? ui::theme::gold : ui::theme::muted);
    }
    int row=0;
    for (std::size_t i=0; i<meta::powers.size(); ++i) {
        const auto& def=meta::powers[i];
        if (def.tab!=tab) continue;
        const float y=top(row);
        const auto buy=buyBox(row++);
        const int level=profile.levels.values[i];
        const bool max=level==def.limit;
        const bool ready=profile.canBuy(i);
        const auto purchaseState=state(buy,ready);
        const auto value = [&](int n) {
            const char* sign=n==0 ? "" : i==std::size_t(meta::Power::Discount) ? "-" : "+";
            return sign+std::to_string(n*def.step)+def.unit;
        };
        c.panel({110,y,1076,80},11);
        c.icon(icons[i],{125,y+10,60,60});
        c.text({198,y+9,301,32},def.name,18,ui::theme::gold,true);
        c.text({198,y+42,301,28},def.description,14,ui::theme::paper,true);

        c.text({506,y+9,124,29},value(level),16,ui::theme::paper,true);
        if (!max) {
            c.icon({Sheet::General,"right"},{628,y+9,28,28});
            c.text({662,y+9,137,29},value(level+1),16,ui::theme::good,true);
        }
        c.text({804,y+9,104,29},"Lv "+std::to_string(level)+"/"+std::to_string(def.limit),14);
        for (int j=0; j<def.limit; ++j) {
            const bool preview=j==level && (purchaseState==ui::State::Hover || purchaseState==ui::State::Pressed);
            const auto part=j<level ? "full" : preview ? "ready" : "empty";
            c.icon({Sheet::Progression,part},{505+32.f*float(j),y+41,27,27});
        }
        if (level>0) {
            c.text({824,y+41,84,27},tab==meta::Tab::Elements ? "Owned" : "Active",
                   13,ui::theme::good);
        } else {
            c.text({824,y+41,84,27},"Off",13,ui::theme::muted);
        }
        if (max) {
            c.icon({Sheet::Progression,"max"},buy);
            c.text(buy,"Max level",16,ui::theme::gold);
        } else {
            const auto cost=std::to_string(meta::cost(level))+" CP";
            const bool locked=!ready && (!profile.writable() || profile.balance>=meta::cost(level));
            const auto label = ready ? "Upgrade  "+cost : locked ? "Locked  "+cost :
                cost+"  (Missing "+std::to_string(meta::cost(level)-profile.balance)+")";
            c.button(buy,label,ui::Tone::Green,purchaseState);
        }
    }
    if (row<5) {
        const auto hint = tab==meta::Tab::Elements ? "Requires an infusion during the run" :
                          tab==meta::Tab::Economy ? "Discounts apply to towers and traps" :
                          "Regeneration triggers after every tenth wave";
        c.text({140,520,1016,51},hint,16,ui::theme::muted);
    }
    const auto invested=profile.levels.invested();
    c.button(back,"Back",ui::Tone::Wood,state(back));
    c.icon({Sheet::Progression,"crystals"},{298,597,244,64});
    c.text({352,608,175,40},std::to_string(profile.balance)+" CP",18,cyan);
    if (profile.failed()) {
        c.text({552,600,324,55},"Check progression.dat",16,ui::theme::bad);
    } else {
        c.text({552,600,324,28},"Permanent bonuses",15,ui::theme::gold);
        c.text({552,629,324,26},"Invested  "+std::to_string(invested)+" CP",14);
    }
    c.button(reset,"Reset upgrades",ui::Tone::Red,state(reset,profile.writable() && invested));
    if (confirming) {
        c.modal({312,224,672,250},"Reset all upgrades?",
                "Refund "+std::to_string(invested)+" CP and clear all levels");
        c.button(cancel,"Cancel",ui::Tone::Wood,ui::pointerState(cancel,mousePos));
        c.button(confirm,"Confirm reset",ui::Tone::Red,ui::pointerState(confirm,mousePos));
    }
}
