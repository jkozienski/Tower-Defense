#include "states/PowerUpsState.h"
#include <cmath>

namespace {
const sf::Color gold(255,210,91), cyan(116,231,251), white(255,239,211);
const sf::Color dark(54,32,26), brown(90,57,39), green(185,234,121);
const sf::FloatRect back(110,628,170,54), reset(894,628,292,54);
const sf::FloatRect cancel(387,382,238,58), confirm(671,382,238,58);
const char* tabs[] = {"Offense","Defense","Economy","Elemental Mastery"};
const sf::Color accents[] = {{255,152,112},{144,215,255},gold,{214,167,255}};
sf::FloatRect tabBox(int index) { return {110+270.f*float(index),91,266,52}; }
float top(int row) { return 155+94.f*float(row); }
sf::FloatRect buyBox(int row) { return {923,top(row)+19,244,48}; }

// Seven-pixel silhouettes in the same order as the upgrade definitions.
constexpr std::array<std::array<unsigned,7>,meta::powers.size()+1> icons{{
    {1,3,6,76,56,24,36}, {72,36,18,9,18,36,72}, {28,34,73,85,73,34,28},
    {8,62,42,119,42,62,8}, {8,73,42,28,42,73,8}, {54,127,127,62,28,8,0},
    {8,28,28,127,28,28,8}, {85,127,127,119,127,107,107}, {0,8,42,42,127,85,127},
    {62,65,93,85,93,65,62}, {28,34,85,127,62,42,0}, {64,126,126,124,64,64,64},
    {97,98,4,8,16,35,67}, {8,12,46,127,119,54,28}, {127,34,20,8,20,34,127},
    {42,8,93,62,93,8,42}, {8,8,28,62,127,119,62}, {62,85,127,34,20,8,0}
}};
void box(sf::RenderTarget& out,sf::FloatRect r,sf::Color c) {
    sf::RectangleShape shape({r.width,r.height});
    shape.setPosition(r.left,r.top);
    shape.setFillColor(c);
    out.draw(shape);
}
void icon(sf::RenderTarget& out,std::size_t i,float x,float y,sf::Color c) {
    std::array<sf::Vertex,7*7*4> pixels;
    std::size_t count = 0;
    for (int row=0;row<7;++row)
        for (int col=0;col<7;++col)
            if (icons[i][row] & (64u>>col)) {
                const float left=x+5.f*float(col), topY=y+5.f*float(row);
                pixels[count++]={{left,topY},c};
                pixels[count++]={{left+5,topY},c};
                pixels[count++]={{left+5,topY+5},c};
                pixels[count++]={{left,topY+5},c};
            }
    out.draw(pixels.data(),count,sf::Quads);
}
}

PowerUpsState::PowerUpsState(sf::RenderWindow* w,TextureManager* textures,SoundManager* sounds,
                             meta::Profile& account) : State(w,textures,sounds),profile(account) {
    prepareBackground("MainMenuBG");
}

void PowerUpsState::handleInput(sf::Event& e) {
    if (!inputEnabled || next.screen!=Screen::Stay) return;
    if (e.type==sf::Event::KeyPressed && e.key.code==sf::Keyboard::Escape) {
        if (confirming) confirming=false;
        else next={Screen::Menu};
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
    out.draw(background);
    box(out,{0,0,1296,720},{20,13,16,184});
    const auto& wood = textureManager->getTexture("GameStateBG");
    drawWoodPanel(out,wood,{82,14,1132,692},gold);
    auto label = [&](std::string value,float x,float y,float width,unsigned size,sf::Color color) {
        sf::Text text(value,font,size);
        while (size>10 && text.getLocalBounds().width>width) text.setCharacterSize(--size);
        const auto bounds = text.getLocalBounds();
        text.setFillColor(color);
        text.setPosition(std::round(x-bounds.left),std::round(y-bounds.top-bounds.height/2));
        out.draw(text);
    };
    auto buttonAt = [&](sf::FloatRect r,const std::string& value,bool enabled,bool selected=false) {
        const bool hover = enabled && r.contains(mousePos) && (!confirming || r.top==confirm.top);
        box(out,r,hover || selected ? gold : sf::Color(49,29,25));
        box(out,{r.left+3,r.top+3,r.width-6,r.height-6},
            !enabled ? sf::Color(73,51,43) : hover || selected ? sf::Color(152,97,46) : brown);
        MenuUI control(font,r,value,19,enabled ? white : sf::Color(171,145,124));
        control.render(&out);
    };
    label("Power Ups",112,55,520,34,gold);
    icon(out,meta::powers.size(),880,39,cyan);
    label(std::to_string(profile.balance)+" CP",932,55,248,26,cyan);
    for (int i=0;i<4;++i) buttonAt(tabBox(i),tabs[i],true,int(tab)==i);
    int row=0;
    for (std::size_t i=0;i<meta::powers.size();++i) {
        const auto& def=meta::powers[i];
        if (def.tab!=tab) continue;
        const float y=top(row);
        const int level=profile.levels.values[i];
        const bool max=level==def.limit;
        const auto value = [&](int n) {
            return std::string(i==std::size_t(meta::Power::Discount) ? "-" : "+")+
                std::to_string(n*def.step)+def.unit;
        };
        box(out,{110,y,1076,86},dark);
        box(out,{114,y+4,1068,78},{76,48,35});
        box(out,{128,y+14,58,58},{117,77,51});
        icon(out,i,140,y+26,accents[int(tab)]);
        label(def.name,202,y+27,306,20,white);
        label(def.description,202,y+58,306,14,{236,198,154});
        label(value(level),530,y+22,155,17,green);
        label("LVL "+std::to_string(level)+"/"+std::to_string(def.limit),766,y+22,134,15,white);
        const float segment=370.f/float(def.limit);
        for (int j=0;j<def.limit;++j)
            box(out,{530+segment*float(j),y+39,segment-4,9},j<level ? gold : sf::Color(40,24,19));
        label(max ? "Fully upgraded" : "Next "+value(level+1),530,y+65,360,14,gold);
        buttonAt(buyBox(row++),max ? "MAX LEVEL" : "Upgrade  "+std::to_string(meta::cost(level))+" CP",profile.canBuy(i));
    }
    buttonAt(back,"Back",true);
    buttonAt(reset,"Reset Upgrades",profile.writable() && profile.levels.invested());
    label(profile.failed() ? "Save unavailable - check progression.dat" : "Permanent bonuses apply to all runs.",
          308,655,558,15,profile.failed() ? accents[0] : white);
    if (confirming) {
        box(out,{0,0,1296,720},{20,10,9,191});
        drawWoodPanel(out,wood,{316,229,664,254},gold);
        label("Reset all upgrades?",385,283,544,26,gold);
        label("Refund "+std::to_string(profile.levels.invested())+" CP and clear all levels",385,337,544,17,white);
        buttonAt(cancel,"Cancel",true);
        buttonAt(confirm,"Confirm reset",true);
    }
}
