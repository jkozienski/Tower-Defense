#include "states/MainMenu.h"
#include "ui/DesignSystem.h"

namespace {
struct Entry {
    const char* label;
    Screen screen;
    ui::Tone tone;
};
constexpr Entry entries[]{
    {"Start Game",Screen::Gameplay,ui::Tone::Gold},
    {"Power Ups",Screen::PowerUps,ui::Tone::Wood},
    {"Options",Screen::Options,ui::Tone::Wood},
    {"High Scores",Screen::HighScores,ui::Tone::Wood},
    {"Quit",Screen::Exit,ui::Tone::Red}
};
constexpr int count = int(std::size(entries));

ui::Box bounds(int i) {
    return {480,277+73.f*float(i),336,68};
}

int hit(sf::Vector2f point) {
    for (int i=0;i<count;++i)
        if (bounds(i).contains(point)) return i;
    return -1;
}

void landscape(sf::RenderTarget& out,const WorldAtlas& world) {
    // Layer tints keep the forest behind the title and the nearer silhouettes.
    const sf::Color night{19,15,37}, dusk{175,73,53}, shadow{19,13,28};
    const sf::Vertex sky[]{
        {{0,0},night},{{1296,0},night},{{0,413},dusk},{{1296,413},dusk},
        {{0,540},shadow},{{1296,540},shadow},{{0,720},night},{{1296,720},night}
    };
    out.draw(sky,std::size(sky),sf::TriangleStrip);
    auto place=[&](const SpriteAtlas& sheet,const char* name,float x,float y,float scale,sf::Color tint) {
        auto sprite=sheet.sprite(name);
        sprite.setPosition(x,y);
        sprite.setScale(scale,scale);
        sprite.setColor(tint);
        out.draw(sprite);
    };
    const auto& trees=world.vegetation;
    const auto& rocks=world.environment;
    constexpr const char* pines[]{"pine1","pine3","pine2","pine4"};
    for (int i=0;i<34;++i)
        place(trees,pines[i%4],float(i*41),465,.45f+.05f*float(i*7%5),{98,50,91});
    for (int i=0;i<15;++i)
        place(rocks,"cliff",float(i*96),542,.85f,{84,65,112});
    const sf::Color stone{207,171,197};
    place(world.structures,"gate_S",195,446,.77f,stone);
    place(rocks,"watchtower",1080,446,1.06f,stone);
    for (int i=0;i<17;++i)
        place(trees,pines[i%4],float(i*82),i==2 ? 648.f : 592.f,.65f+.08f*float(i*3%5),{68,63,112});
    for (int i=0;i<11;++i)
        place(trees,pines[i%4],float(i*130),795,1.15f,{39,38,72});
    for (float side : {-1.f,1.f}) {
        place(trees,"pine2",648+side*612,580,1.92f,{62,59,101});
        place(trees,"pine1",648+side*515,649,1.26f,{84,75,118});
        place(rocks,"boulder",648+side*363,746,1.34f,{105,80,107});
        place(rocks,"torch",648+side*328,625,.8f,sf::Color::White);
        place(trees,"pine3",648+side*647,816,1.75f,{36,34,61});
        place(trees,"bush",648+side*478,783,1.25f,{62,52,84});
    }
}
}

void MainMenu::activate(int index) {
    if (index<0 || next.screen!=Screen::Stay) return;
    next={entries[index].screen};
    soundManager->getSound("ButtonClick").play();
    if (next.screen==Screen::Gameplay) soundManager->getMusic("MainTheme").stop();
}

void MainMenu::handleInput(sf::Event& event) {
    using E=sf::Event;
    using K=sf::Keyboard;
    if (!inputEnabled || next.screen!=Screen::Stay) return;
    if (event.type==E::MouseMoved) {
        hovered=hit(window->mapPixelToCoords({event.mouseMove.x,event.mouseMove.y}));
        focus=-1;
    } else if ((event.type==E::MouseButtonPressed || event.type==E::MouseButtonReleased)
               && event.mouseButton.button==sf::Mouse::Left) {
        hovered=hit(window->mapPixelToCoords({event.mouseButton.x,event.mouseButton.y}));
        focus=-1;
        if (event.type==E::MouseButtonPressed) pressed=hovered;
        else {
            if (pressed==hovered) activate(pressed);
            pressed=-1;
        }
    } else if (event.type==E::KeyPressed) {
        const auto key=event.key.code;
        if (key==K::Up || key==K::Down || key==K::Tab) {
            const bool back=key==K::Up || (key==K::Tab && event.key.shift);
            focus=focus<0 ? (back ? count-1 : 0) : (focus+(back ? count-1 : 1))%count;
            hovered=pressed=-1;
        } else if (key==K::Enter || key==K::Space) activate(focus);
    }
}

void MainMenu::updateKeybinds(const float&) { checkForQuit(); }

void MainMenu::update(const float& dt) {
    if (!inputEnabled) hovered=pressed=focus=-1;
    updateKeybinds(dt);
}

void MainMenu::render(sf::RenderTarget* target) {
    if (!target) target=window;
    landscape(*target,textureManager->getWorldAtlas());
    ui::Canvas c(*target,textureManager->getUIAtlas(),font);
    c.icon({Sheet::Elements,"fire_icon"},{594,4,108,100});
    c.icon({Sheet::Decor,"flourish_left"},{488,50,106,48});
    c.icon({Sheet::Decor,"flourish_right"},{702,50,106,48});
    c.text({138,102,1020,87},"THE LAST EMBER",68,{145,53,24});
    c.text({138,95,1020,87},"THE LAST EMBER",68,ui::theme::gold);
    c.icon({Sheet::Decor,"banner"},{302,182,692,70});
    c.text({364,192,568,50},"Defend the flame. Defy the darkness.",18,ui::theme::paper);
    c.panel({445,256,406,405});
    for (int i=0;i<count;++i) {
        const auto b=bounds(i);
        const auto state=focus==i ? ui::State::Focus : hovered!=i ? ui::State::Normal :
                         pressed==i ? ui::State::Pressed : ui::State::Hover;
        c.button(b,entries[i].label,entries[i].tone,state);
        if (state!=ui::State::Normal) {
            c.icon({Sheet::Decor,"gold"},{462,b.top+26,16,16});
            c.icon({Sheet::Decor,"gold"},{818,b.top+26,16,16});
        }
    }
    c.divider({526,675,244,28});
}
