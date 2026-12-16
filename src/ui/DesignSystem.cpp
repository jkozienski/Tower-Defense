#include "ui/DesignSystem.h"
#include <cmath>

namespace ui {
namespace {
Box inset(Box b,float d) { return {b.left+d,b.top+d,b.width-2*d,b.height-2*d}; }
sf::Color tint(State s) {
    if (s==State::Disabled) return {145,145,145};
    if (s==State::Pressed) return {196,165,127};
    return sf::Color::White;
}
bool highlighted(State s) { return s==State::Selected || s==State::Focus || s==State::Hover; }
int variant(State s) {
    if (s==State::Disabled) return 3;
    if (s==State::Pressed) return 2;
    return highlighted(s) ? 1 : 0;
}
}

void Canvas::text(Box b, const sf::String& value, unsigned size, sf::Color color, bool left) const {
    if (value.isEmpty() || b.width<=4 || b.height<=4) return;
    sf::Text label(value,font,size);
    label.setFillColor(color);
    label.setOutlineColor(theme::ink);
    label.setOutlineThickness(size>=theme::heading ? 3 : theme::outline);
    auto bounds=label.getLocalBounds();
    while (size>8 && (bounds.width>b.width-4 || bounds.height>b.height-4)) {
        label.setCharacterSize(--size);
        bounds=label.getLocalBounds();
    }
    if (bounds.width<=0 || bounds.height<=0) return;
    const float k=std::min({1.f,(b.width-4)/bounds.width,(b.height-4)/bounds.height});
    label.setScale(k,k);
    label.setPosition(std::round(b.left+(left ? 2 : (b.width-bounds.width*k)/2)-bounds.left*k),
                      std::round(b.top+(b.height-bounds.height*k)/2-bounds.top*k));
    out.draw(label);
}

void Canvas::icon(Icon id, Box b, sf::Color color) const {
    auto sprite=atlas[id.sheet].sprite(id.name);
    const auto r=sprite.getLocalBounds();
    const float scale=std::min(b.width/r.width,b.height/r.height);
    sprite.setScale(scale,scale);
    sprite.setPosition(std::round(b.left+b.width/2),std::round(b.top+b.height/2));
    sprite.setColor(color);
    out.draw(sprite);
}

void Canvas::stretch(Icon id, Box b, sf::Color color) const {
    auto sprite=atlas[id.sheet].sprite(id.name);
    sprite.setOrigin(0,0);
    const auto r=sprite.getLocalBounds();
    sprite.setScale(b.width/r.width,b.height/r.height);
    sprite.setPosition(b.left,b.top);
    sprite.setColor(color);
    out.draw(sprite);
}

void Canvas::panel(Box b, float edge) const {
    // Slice a continuous panel to avoid sampling the transparent gutters of
    // the separate parts. Each corner keeps the same size as the box grows.
    const auto r=atlas[Sheet::Panels].at("panel").rect;
    constexpr int border=48;
    const int u[]{r.left,r.left+border,r.left+r.width-border,r.left+r.width};
    const int v[]{r.top,r.top+border,r.top+r.height-border,r.top+r.height};
    edge=std::min({edge,b.width/2,b.height/2});
    const float xs[]{b.left,b.left+edge,b.left+b.width-edge,b.left+b.width};
    const float ys[]{b.top,b.top+edge,b.top+b.height-edge,b.top+b.height};
    sf::Vertex quads[36];
    for (int j=0;j<3;++j) for (int i=0;i<3;++i) {
        const int index=3*j+i;
        for (int k=0;k<4;++k) {
            const int dx=k==1 || k==2, dy=k>=2;
            quads[4*index+k]={{std::round(xs[i+dx]),std::round(ys[j+dy])},
                              {float(u[i+dx]),float(v[j+dy])}};
        }
    }
    out.draw(quads,36,sf::Quads,&atlas[Sheet::Panels].texture());
}

void Canvas::divider(Box b) const {
    icon({Sheet::Panels,"divider"},b);
}
void Canvas::badge(Box b,const sf::String& value) const {
    icon({Sheet::Hud,"badge"},b);
    text(inset(b,6),value,theme::caption,theme::paper);
}
void Canvas::health(Box b,int current,int maximum) const {
    progress(b,maximum>0 ? float(current)/float(maximum) : 0.f,theme::bad);
}
void Canvas::header(Box b, const sf::String& title) const {
    text({b.left,b.top,b.width,b.height-10},title,theme::heading,theme::gold);
    divider({b.left,b.top+b.height-theme::gap,b.width,theme::gap});
}

void Canvas::button(Box b, const sf::String& value, Tone tone, State s) const {
    constexpr const char* names[][4]{
        {"wood_normal","wood_hover","wood_pressed","wood_disabled"},
        {"gold_normal","gold_hover","gold_pressed","gold_disabled"},
        {"green_normal","green_hover","green_pressed","green_disabled"},
        {"red_normal","red_hover","red_pressed","red_disabled"}};
    stretch({Sheet::Buttons,names[int(tone)][variant(s)]},b);
    if (s==State::Pressed) b.top+=2;
    text(inset(b,9),value,theme::body,s==State::Disabled ? theme::muted : theme::paper);
}

void Canvas::iconButton(Box b, Icon id, State s) const {
    constexpr const char* names[]{"square_normal","square_hover","square_pressed","square_disabled"};
    icon({Sheet::Buttons,names[variant(s)]},b);
    icon(id,inset(b,b.width*.21f),tint(s));
}
void Canvas::tab(Box b, const sf::String& value, State s) const {
    const char* name=s==State::Selected ? "selected" : s==State::Disabled ? "disabled" :
                     s==State::Normal ? "normal" : "hover";
    stretch({Sheet::Tabs,name},b,tint(s));
    text(inset(b,8),value,theme::body,s==State::Selected ? theme::gold : theme::paper);
}
void Canvas::slot(Box b, Icon id, State s) const {
    icon({Sheet::Tabs,highlighted(s) ? "slot_selected" : "slot"},b,tint(s));
    icon(id,inset(b,b.width*.15f),tint(s));
}
void Canvas::check(Box b, bool checked, State s) const {
    if (highlighted(s)) icon({Sheet::Tabs,"frame_gold"},inset(b,-3));
    icon({Sheet::Tabs,checked ? "checked" : "unchecked"},b,tint(s));
}
void Canvas::progress(Box b, float value, sf::Color color) const {
    stretch({Sheet::Hud,"track"},b);
    const float pad=std::round(b.width*.066f);
    b={b.left+pad,b.top+std::round(b.height*.28f),b.width-2*pad,std::round(b.height*.44f)};
    sf::RectangleShape fill({std::round(b.width*std::clamp(value,0.f,1.f)),b.height});
    fill.setPosition(b.left,b.top);
    fill.setFillColor(color);
    out.draw(fill);
}
float Canvas::sliderValue(Box b,float x) {
    return std::clamp((x-b.left-b.height/2)/std::max(1.f,b.width-b.height),0.f,1.f);
}
void Canvas::slider(Box b,float value,State s) const {
    progress({b.left,b.top+b.height*.25f,b.width,b.height*.5f},value,theme::gold);
    icon({Sheet::Decor,highlighted(s) ? "gold" : "silver"},
         {b.left+(b.width-b.height)*std::clamp(value,0.f,1.f),b.top,b.height,b.height},tint(s));
}
void Canvas::tooltip(Point p,const sf::String& title,const sf::String& detail) const {
    const auto& view=out.getView();
    const auto start=view.getCenter()-view.getSize()/2.f;
    const auto end=start+view.getSize();
    const float w=std::min(320.f,view.getSize().x),h=std::min(100.f,view.getSize().y);
    float x=p.x+16,y=p.y+16;
    if (x+w>end.x) x=p.x-w-16;
    if (y+h>end.y) y=p.y-h-16;
    x=std::clamp(x,start.x,end.x-w);
    y=std::clamp(y,start.y,end.y-h);
    panel({x,y,w,h},16);
    text({x+16,y+14,w-32,32},title,theme::body,theme::gold,true);
    text({x+16,y+48,w-32,34},detail,theme::caption,theme::paper,true);
}
void Canvas::counter(Box b,Icon id,int value) const {
    stretch({Sheet::Hud,"resource1"},b);
    icon(id,{b.left+8,b.top+6,b.height-12,b.height-12});
    text({b.left+b.height,b.top,b.width-b.height-8,b.height},std::to_string(value),theme::body,theme::gold);
}
void Canvas::cardFrame(Box b,Rarity rarity,State s) const {
    constexpr const char* frames[][3]{{"common","common_hover","common_selected"},
        {"rare","rare_hover","rare_selected"},{"epic","epic_hover","epic_selected"}};
    const int i=int(rarity);
    icon({Sheet::Cards,frames[i][s==State::Selected ? 2 : highlighted(s) ? 1 : 0]},b,tint(s));
}
void Canvas::card(Box b,Rarity rarity,Icon id,const sf::String& name,const sf::String& effect,State s) const {
    constexpr const char* labels[]{"Common","Rare","Epic"};
    const int i=int(rarity);
    cardFrame(b,rarity,s);
    auto row=[&](float y,float h){return Box(b.left+b.width*.12f,b.top+b.height*y,b.width*.76f,b.height*h);};
    text(row(.09f,.12f),labels[i],theme::caption,theme::rarity[i]);
    icon(id,row(.29f,.30f),tint(s));
    text(row(.62f,.12f),name,theme::body,theme::paper);
    text(row(.75f,.11f),effect,theme::caption,theme::good);
}
void Canvas::modal(Box b,const sf::String& title,const sf::String& message) const {
    const auto& v=out.getView();
    sf::RectangleShape shade(v.getSize());
    shade.setPosition(v.getCenter()-v.getSize()/2.f);
    shade.setFillColor({9,6,12,190});
    out.draw(shade);
    panel(b);
    header({b.left+20,b.top+22,b.width-40,46},title);
    text({b.left+24,b.top+80,b.width-48,46},message);
}
void Canvas::scroll(Box b,const Scroll& scroll,int count,int visible) const {
    if (count<=visible || visible<=0) return;
    panel(b,4);
    const float h=std::min(b.height,std::max(b.width,b.height*float(visible)/float(count)));
    const float y=(b.height-h)*float(scroll.first)/float(count-visible);
    sf::RectangleShape thumb({b.width-4,h-4});
    thumb.setPosition(b.left+2,std::round(b.top+y)+2);
    thumb.setFillColor(theme::gold);
    out.draw(thumb);
}
}
