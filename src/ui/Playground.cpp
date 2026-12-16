#include "ui/Playground.h"
#include <cmath>

namespace ui {
namespace {
constexpr std::array pages{"Controls","Rewards","Atlases","Style"};
constexpr std::array sheets{"Panels and frames","Buttons","Tabs and slots","General icons","Combat",
                             "Elements","Upgrade cards","Progression","HUD","Logo and decorations"};
constexpr std::array stats{"Damage","Attack speed","Range","Critical hit","Health","Movement","Gold","Cooldown","Armor","Kills"};
constexpr std::array icons{"damage","speed","range","critical","health","movement","gold","cooldown","armor","kills"};
constexpr std::array elements{"fire","frost","lightning","poison"};
constexpr std::array symbols{"fire_icon","ice_icon","lightning_icon","poison_icon"};
const Box confirm{544,384,208,60};
const Box listArea{882,244,346,322};
constexpr int visibleRows=5;
}
int Playground::count() const { return modal ? 1 : page==0 ? 15 : page==1 ? 7 : page==2 ? 6 : 4; }
Box Playground::bounds(int id) const {
    if (id<4) return {254+200.f*float(id),100,188,54};
    if (page==1) return {202+324.f*float(id-4),212,244,318};
    if (page==2) return {id==4 ? 100.f : 1132.f,352,64,64};
    if (id<7) return {94,245+72.f*float(id-4),252,60};
    if (id==7) return {478,252,44,44};
    if (id==8) return {476,350,344,36};
    if (id<13) return {480+86.f*float(id-9),506,76,76};
    return {id==13 ? 90.f : 285.f,536,60,60};
}
int Playground::hit() const {
    if (modal) return confirm.contains(cursor) ? 0 : -1;
    for (int i=0;i<count();++i) if (bounds(i).contains(cursor)) return i;
    return -1;
}
State Playground::state(int id,bool chosen) const {
    if (modal) return State::Normal;
    if (bounds(id).contains(cursor)) return pressed==id ? State::Pressed : chosen ? State::Selected : State::Hover;
    if (id==focus) return State::Focus;
    return chosen ? State::Selected : State::Normal;
}
void Playground::activate(int id) {
    if (id<0) return;
    if (modal) { modal=false; focus=-1; return; }
    if (id<4) { page=id; focus=-1; return; }
    if (page==1) { selected=id-4; return; }
    if (page==2) { sheet=(sheet+(id==4 ? 9 : 1))%10; return; }
    if (id==4) modal=true;
    if (id==5 || id==7) checked=!checked;
    if (id==6) { checked=true; volume=.65f; element=0; list.first=0; }
    if (id>=9 && id<13) element=id-9;
    if (id>=13) list.move(id==13 ? -1 : 1,int(stats.size()),visibleRows);
}

bool Playground::event(const sf::Event& e,const sf::RenderTarget& target) {
    using E=sf::Event;
    using K=sf::Keyboard;
    auto point=[&](int x,int y){cursor=target.mapPixelToCoords({x,y});};
    if (e.type==E::MouseMoved) {
        point(e.mouseMove.x,e.mouseMove.y);
        if (pressed==8) volume=Canvas::sliderValue(bounds(8),cursor.x);
    }
    if ((e.type==E::MouseButtonPressed || e.type==E::MouseButtonReleased) && e.mouseButton.button==sf::Mouse::Left) {
        point(e.mouseButton.x,e.mouseButton.y);
        if (e.type==E::MouseButtonPressed) {
            pressed=hit();
            focus=-1;
            if (pressed==8) volume=Canvas::sliderValue(bounds(8),cursor.x);
        } else {
            if (pressed==hit()) activate(pressed);
            pressed=-1;
        }
    }
    if (e.type==E::MouseWheelScrolled && !modal) {
        point(e.mouseWheelScroll.x,e.mouseWheelScroll.y);
        int delta=e.mouseWheelScroll.delta>0 ? -1 : 1;
        if (page==0 && listArea.contains(cursor)) list.move(delta,int(stats.size()),visibleRows);
        if (page==2) sheet=(sheet+delta+10)%10;
    }
    if (e.type!=E::KeyPressed) return true;
    const auto key=e.key.code;
    cancel();
    if (key==K::Escape) {
        if (!modal) return false;
        modal=false; focus=-1;
    } else if (modal) {
        if (key==K::Enter || key==K::Space) activate(0);
    } else if (key>=K::Num1 && key<=K::Num4) activate(key-K::Num1);
    else if (key==K::Tab) focus=focus<0 ? (e.key.shift ? count()-1 : 0) : (focus+(e.key.shift ? count()-1 : 1))%count();
    else if (key==K::Enter || key==K::Space) activate(focus);
    else if (key==K::Left || key==K::Right) {
        const int delta=key==K::Left ? -1 : 1;
        if (page==2) sheet=(sheet+delta+10)%10;
        else if (page==1) selected=(selected+delta+3)%3;
        else volume=std::clamp(volume+.05f*float(delta),0.f,1.f);
    } else if (key==K::Up || key==K::Down) list.move(key==K::Up ? -1 : 1,int(stats.size()),visibleRows);
    return true;
}

void Playground::controls(const Canvas& c) const {
    c.header({60,176,320,50},"Buttons");
    c.button(bounds(4),"Open dialog",Tone::Gold,state(4));
    c.button(bounds(5),checked ? "Sound on" : "Sound off",Tone::Green,state(5));
    c.button(bounds(6),"Reset",Tone::Red,state(6));
    c.button({94,461,252,60},"Disabled",Tone::Wood,State::Disabled);
    c.iconButton(bounds(13),{Sheet::General,"left"},state(13));
    c.iconButton(bounds(14),{Sheet::General,"right"},state(14));
    c.text({153,540,130,50},"Scroll",theme::caption,theme::muted);
    c.header({476,176,344,50},"Settings");
    c.check(bounds(7),checked,state(7));
    c.text({540,250,276,44},"Sound effects",theme::body,theme::paper,true);
    c.text({478,310,340,36},"Volume    "+std::to_string(int(std::round(volume*100)))+"%",theme::body,theme::paper,true);
    c.slider(bounds(8),volume,state(8));
    c.text({478,404,340,36},"Progress",theme::body,theme::paper,true);
    c.progress({476,448,344,30},.72f);
    for (int i=0;i<4;++i)
        c.slot(bounds(9+i),{Sheet::Elements,symbols[i]},state(9+i,element==i));
    c.text({476,578,344,30},elements[element],theme::caption,theme::elements[element]);
    c.header({884,176,340,50},"Statistics");
    for (int i=0;i<visibleRows;++i) {
        const auto idx=std::size_t(list.first+i);
        const float y=250+62.f*float(i);
        c.icon({Sheet::Combat,icons[idx]},{902,y,46,46});
        c.text({962,y,234,46},stats[idx],theme::body,theme::paper,true);
    }
    c.scroll({1210,246,14,300},list,int(stats.size()),visibleRows);
    c.text({886,561,334,36},std::to_string(list.first+1)+" - "+std::to_string(list.first+visibleRows)+" / 10",theme::caption,theme::muted);
    if (!modal && hit()>=9 && hit()<13) c.tooltip(cursor,elements[hit()-9],"Select this element");
}
void Playground::rewards(const Canvas& c) const {
    constexpr std::array names{"Stronghold","Frost","Fortune"};
    constexpr std::array detail{"+10 health","Ice infusion","+15% gold"};
    constexpr std::array art{"health","frost","income"};
    for (int i=0;i<3;++i)
        c.card(bounds(4+i),Rarity(i),{Sheet::Progression,art[i]},names[i],detail[i],state(4+i,selected==i));
    c.counter({395,551,154,56},{Sheet::General,"coin"},1250);
    c.counter({571,551,154,56},{Sheet::General,"crystal"},47);
    c.counter({747,551,154,56},{Sheet::General,"heart"},10);
}
void Playground::browser(const Canvas& c) const {
    const auto id=Sheet(sheet);
    const auto& entries=atlas[id].entries();
    c.header({290,173,716,48},std::to_string(sheet+1)+" / 10    "+sheets[sheet]);
    c.iconButton(bounds(4),{Sheet::General,"left"},state(4));
    c.iconButton(bounds(5),{Sheet::General,"right"},state(5));
    const auto dimensions=atlas[id].texture().getSize();
    c.text({200,573,896,35},std::to_string(dimensions.x)+" x "+std::to_string(dimensions.y)+
           "    RGBA    "+std::to_string(entries.size())+" regions",theme::caption,theme::muted);
    const int columns=entries.size()>40 ? 11 : entries.size()>20 ? 8 : 6;
    const float w=900.f/float(columns);
    const float h=330.f/std::ceil(float(entries.size())/float(columns));
    int i=0;
    std::string hover;
    for (const auto& [name,region] : entries) {
        Box b{198+w*float(i%columns),234+h*float(i/columns),w,h};
        c.icon({id,name},{b.left+6,b.top+4,w-12,h-8});
        if (b.contains(cursor)) hover=name;
        ++i;
    }
    if (!hover.empty()) c.tooltip(cursor,hover,"Atlas region");
}
void Playground::style(const Canvas& c) const {
    c.header({116,185,470,52},"Typography");
    c.text({104,252,486,62},"The Last Ember",theme::title,theme::gold);
    c.text({104,328,486,44},"Section heading",theme::heading,theme::paper);
    c.text({104,385,486,40},"Body text",theme::body,theme::paper);
    c.text({104,436,486,36},"Secondary label",theme::caption,theme::muted);
    c.header({535,185,214,52},"Icon scale");
    float x=564;
    for (float size : theme::iconSizes) {
        c.icon({Sheet::General,"heart"},{x,282-size/2,size,size});
        x+=size+theme::gap*2;
    }
    c.health({550,333,184,30},7,10);
    c.badge({586,394,112,64},"7");
    c.header({688,185,480,52},"Button states");
    constexpr std::array labels{"Normal","Hover","Pressed","Disabled"};
    constexpr std::array states{State::Normal,State::Hover,State::Pressed,State::Disabled};
    for (int i=0;i<4;++i)
        c.button({797,252+63.f*float(i),262,56},labels[i],Tone::Wood,states[i]);
    constexpr std::array roles{"Title","Body","Muted","Success","Danger","Common","Rare","Epic"};
    const std::array colors{theme::gold,theme::paper,theme::muted,theme::good,theme::bad,
                            theme::rarity[0],theme::rarity[1],theme::rarity[2]};
    for (int i=0;i<8;++i)
        c.text({96+138.f*float(i),531,138,52},roles[i],theme::body,colors[i]);
}

void Playground::render(sf::RenderTarget& target) const {
    target.clear(theme::ground);
    Canvas c(target,atlas,font);
    c.icon({Sheet::Decor,"banner"},{249,9,798,80});
    c.text({340,19,616,60},"The Last Ember",theme::title,theme::gold);
    c.text({34,23,200,50},"UI Playground",theme::body,theme::muted);
    c.text({1062,23,200,50},"F8   Close",theme::body,theme::gold);
    for (int i=0;i<4;++i) c.tab(bounds(i),pages[i],state(i,page==i));
    if (page==0) {
        c.panel({30,150,380,486});
        c.panel({428,150,430,486});
        c.panel({876,150,390,486});
        controls(c);
    } else {
        c.panel({30,150,1236,486});
        if (page==1) rewards(c);
        else if (page==2) browser(c);
        else style(c);
    }
    c.text({40,656,1216,36},"1 - 4   Pages      Tab   Focus      Enter   Select      Arrows   Adjust      Esc   Back",theme::caption,theme::muted);
    if (modal) {
        c.modal({384,240,528,232},"Preview","Changes here only affect this preview.");
        c.button(confirm,"Continue",Tone::Gold,pressed==0 ? State::Pressed : hit()==0 ? State::Hover : State::Normal);
    }
}
}
