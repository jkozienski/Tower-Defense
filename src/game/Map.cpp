#include <SFML/OpenGL.hpp>
#include <random>
#include <numbers>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "game/Map.h"

namespace {
Route loadRoute(const std::string& filename) {
    std::ifstream input(filename);
    if (!input) throw std::runtime_error("Cannot open map: " + filename);
    return MapGenerator::read(input);
}

bool road(char tile) {
    return tile == 'T' || tile == 'X' || tile == 'E';
}

void shade(sf::VertexArray& mesh, sf::FloatRect r, sf::Color color) {
    for (auto p : {sf::Vector2f(r.left,r.top), {r.left+r.width,r.top},
                   {r.left+r.width,r.top+r.height}, {r.left,r.top+r.height}})
        mesh.append(sf::Vertex(p,color));
}

void appendTile(sf::VertexArray& mesh, sf::FloatRect cell, sf::FloatRect visible, sf::IntRect rect) {
    // At 128 -> 48, some pixel centers land exactly between texels. Inset the
    // source slightly so clipping a quad cannot change nearest-neighbor ties.
    constexpr float inset = 0.125f;
    const auto vertex = [&](float x, float y) {
        const float u = float(rect.left) + inset + (x-cell.left)/cell.width * (float(rect.width)-2*inset);
        const float v = float(rect.top) + inset + (y-cell.top)/cell.height * (float(rect.height)-2*inset);
        mesh.append(sf::Vertex({x,y},{u,v}));
    };
    const float right = visible.left + visible.width, bottom = visible.top + visible.height;
    vertex(visible.left, visible.top);
    vertex(right, visible.top);
    vertex(right, bottom);
    vertex(visible.left, bottom);
}
}

Map::Map(const std::string& filename, float tw, float th, TextureManager* textures,
         std::optional<sf::FloatRect> field)
    : Map(loadRoute(filename),tw,th,textures,field) {}

Map::Map(Route route, float tw, float th, TextureManager* textures, std::optional<sf::FloatRect> field)
    : grid(std::move(route.grid)), terrainAtlas(textures->getWorldAtlas().terrain), widthTile(tw), heightTile(th) {
    if (tw <= 0 || th <= 0 || grid.empty() || route.cells.size() < 2) throw std::runtime_error("Invalid map");
    const auto size = getSize();
    previewField = field;
    pathDistance = static_cast<int>(route.cells.size()) - 1;
    std::uint32_t pattern = 0;
    for (auto cell : route.cells) {
        const auto center = getTilePosition(static_cast<float>(cell.x),static_cast<float>(cell.y));
        distances.push_back(points.empty() ? 0.0 : distances.back() + (points.back().x == center.x ? th : tw));
        points.push_back(center);
        pattern = pattern * 31u + static_cast<unsigned>(cell.y * size.x + cell.x);
    }

    // Identical routes always have identical scenery. Never consume gameplay RNG.
    std::minstd_rand variation(pattern);
    for (int y = 0; y < size.y; ++y) {
        for (int x = 0; x < size.x; ++x) {
            const auto roll = variation();
            const sf::FloatRect cell(float(x)*tw, float(y)*th, tw, th);
            const auto variant = roll % 24;
            if (!road(grid[y][x]) && roll%5==0) shade(banks,cell,{52,89,27,15});
            const auto name = "grass"+std::to_string(variant<4 ? variant+4 : variant%4);
            appendTile(terrain,cell,cell,terrainAtlas.at(name).rect);
        }
    }
    buildRoad();
    ribbon();
}

sf::Vector2i Map::getSize() const {
    return sf::Vector2i(static_cast<int>(grid.front().size()), static_cast<int>(grid.size()));
}

char Map::getTile(float x, float y) const {
    if (!(y >= 0 && y < static_cast<float>(grid.size()))) return 'S';
    const auto& row = grid[static_cast<std::size_t>(y)];
    if (!(x >= 0 && x < static_cast<float>(row.size()))) return 'S';
    return row[static_cast<std::size_t>(x)];
}

const float& Map::getWidthTile() const
{
    return this->widthTile;
}

const float& Map::getHeightTile() const
{
    return this->heightTile;
}

float Map::getHeightMap() const
{
    return this->heightTile * static_cast<float>(getSize().y);
}
float Map::getWidthMap() const
{
    return this->widthTile * static_cast<float>(getSize().x);
}

sf::Vector2f Map::getEndTilePosition() const { return points.back(); }
sf::Vector2f Map::getPathTile() const { return points.front(); }

const int& Map::getPathDistance() const {
    return this->pathDistance;
}

void Map::configureBuildArea(sf::FloatRect field, sf::FloatRect entrance, sf::FloatRect gate) {
    // Apply the current HUD after route validation. Preserve roads and authored
    // obstacles inside the original play area, including on the fallback map.
    // Keep each structure's height but ignore transparent side gutters extending
    // into the next column. The road itself already blocks the doorway.
    const auto footprint = [&](sf::FloatRect sprite) {
        const float col = std::floor((sprite.left+sprite.width/2)/widthTile);
        return sf::FloatRect(col*widthTile,sprite.top,widthTile,sprite.height);
    };
    const auto caveArea = footprint(entrance), gateArea = footprint(gate);
    const auto size = getSize();
    for (int y=0; y<size.y; ++y) {
        for (int x=0; x<size.x; ++x) {
            auto& tile = grid[y][x];
            if (tile!='.' && !(tile=='S' && MapGenerator::legacyMargin(x,y,size.x,size.y))) continue;
            const sf::FloatRect cell(float(x)*widthTile,float(y)*heightTile,widthTile,heightTile);
            sf::FloatRect visible;
            const bool fits = field.intersects(cell,visible) && visible==cell;
            tile = fits && !caveArea.intersects(cell) && !gateArea.intersects(cell) ? '.' : 'S';
        }
    }
}

bool Map::canPlaceTower(float x, float y) const {
    return getTile(x,y)=='.';
}

const std::vector<std::vector<char>>& Map::getGrid() const {
    return grid;
}

sf::Vector2f Map::getTilePosition(float x, float y) const
{
    return sf::Vector2f(x * this->widthTile + this->widthTile / 2.0f, y * this->heightTile + this->heightTile / 2.0f);
}

namespace {
using V = sf::Vector2f;
float length(V v) { return std::hypot(v.x,v.y); }
V normal(V v) { return {-v.y,v.x}; }
}

void Map::straight(V a,V b,float phase,float progress) {
    const float span=length(b-a);
    if (span<.001f) return;
    const V t=(b-a)/span, n=normal(t);
    const int steps=int(std::ceil(span/2));
    for (int i=0;i<steps;++i) {
        const float s=span*float(i)/float(steps);
        // Fade both displacement and slope to zero at the arc joins.
        const float u=std::numbers::pi_v<float>*s/span;
        const float envelope=std::sin(u)*std::sin(u);
        const float amplitude=6.f*std::min(1.f,span*span/32400.f);
        const float angle=phase+s*.026f;
        const float slope=amplitude*(std::sin(2*u)*std::numbers::pi_v<float>/span*std::sin(angle)
                                     +envelope*.026f*std::cos(angle));
        const V tangent=t+n*slope;
        sections.push_back({a+t*s+n*(amplitude*envelope*std::sin(angle)),normal(tangent)/length(tangent),progress+s});
    }
}

void Map::buildRoad() {
    // All art is authored in 48-unit tiles. Progress remains logical arc length
    // along the original polyline, even where the rendered arc is shorter.
    float progress=0;
    std::vector<V> corners{points.front()};
    for (std::size_t i=1;i+1<points.size();++i)
        if (points[i]-points[i-1]!=points[i+1]-points[i]) corners.push_back(points[i]);
    corners.push_back(points.back());
    V start=corners.front();
    for (std::size_t i=1;i+1<corners.size();++i) {
        V in=corners[i]-corners[i-1], out=corners[i+1]-corners[i];
        const float r=std::min({30.f,length(in)/2,length(out)/2});
        in/=length(in);
        out/=length(out);
        const V entry=corners[i]-in*r;
        straight(start,entry,float(i)*2.4f,progress);
        progress+=length(entry-start);
        for (int j=0;j<32;++j) {
            const float a=float(j)*std::numbers::pi_v<float>/64;
            const V tangent=in*std::cos(a)+out*std::sin(a);
            sections.push_back({entry+in*(r*std::sin(a))+out*(r*(1-std::cos(a))),normal(tangent),progress+2*r*float(j)/32});
        }
        progress+=2*r;
        start=corners[i]+out*r;
    }
    straight(start,corners.back(),float(corners.size())*2.4f,progress);
    const V end=points.back()-points[points.size()-2];
    sections.push_back({points.back(),normal(end)/length(end),float(distances.back())});
}

void Map::ribbon() {
    // Repeat whole atlas strips along the arc, sharing both edges at every join.
    unsigned tile=0;
    float distance=0;
    for (std::size_t i=1;i<sections.size();++i) {
        const auto [a,n,s0]=sections[i-1];
        const auto [b,m,s1]=sections[i];
        const float next=distance+length(b-a);
        const auto rect=terrainAtlas.at(tile%2 ? "roadA10" : "roadB10").rect;
        const float u=float(rect.left)+distance*128/48;
        const float v=float(rect.left)+std::min(127.9f,next*128/48);
        const float mid=float(rect.top)+64;
        terrain.append({a-n*16.f,{u,mid-41}});
        terrain.append({b-m*16.f,{v,mid-41}});
        terrain.append({b+m*16.f,{v,mid+41}});
        terrain.append({a+n*16.f,{u,mid+41}});
        distance=next;
        if (distance>=48) { distance=0; ++tile; }
        for (float side : {-1.f,1.f}) {
            auto band=[&](float lo,float hi,sf::Color color) {
                banks.append({a+n*(lo*side),color});
                banks.append({b+m*(lo*side),color});
                banks.append({b+m*(hi*side),color});
                banks.append({a+n*(hi*side),color});
            };
            const bool dark=(n.x+n.y)*side<0;
            band(12,14,{44,25,26,sf::Uint8(dark ? 58 : 22)});
            band(14,16,{37,20,20,sf::Uint8(dark ? 145 : 88)});
            const unsigned noise=unsigned(i)*2654435761u >> 24;
            band(16,18,noise<36 ? sf::Color(96,111,27) :
                 dark ? sf::Color(70,46,29,235) : sf::Color(131,89,48,220));
            band(18,20,noise<66 ? sf::Color(167,181,43,185) : sf::Color(71,97,20,150));
            if (noise<55) band(20,22,{188,202,48,156});
        }
    }
}


sf::Vector2f Map::roadPosition(double progress,float lane) const {
    const auto next=std::upper_bound(sections.begin(),sections.end(),progress,
        [](double d,const Section& section){ return d<section.progress; });
    const auto& b=next==sections.end() ? sections.back() : *next;
    if (next==sections.begin() || next==sections.end()) return b.p+b.n*lane;
    const auto& a=*(next-1);
    const float t=float((progress-a.progress)/(b.progress-a.progress));
    return (a.p+a.n*lane)*(1-t)+(b.p+b.n*lane)*t;
}

void Map::render(sf::RenderTarget* target, bool extend) const {
    // A second view would shift nearest-neighbour texel ties in the preview.
    const bool crop = !extend && previewField.has_value();
    GLint previous[4]{};
    GLboolean enabled=GL_FALSE;
    if (crop) {
        target->setActive(true);
        const auto& f=*previewField;
        const auto tl=target->mapCoordsToPixel({f.left,f.top});
        const auto br=target->mapCoordsToPixel({f.left+f.width,f.top+f.height});
        enabled=glIsEnabled(GL_SCISSOR_TEST);
        glGetIntegerv(GL_SCISSOR_BOX,previous);
        glEnable(GL_SCISSOR_TEST);
        glScissor(tl.x,int(target->getSize().y)-br.y,br.x-tl.x,br.y-tl.y);
    }
    target->draw(terrain, &terrainAtlas.texture());
    target->draw(banks);
    if (crop) {
        glScissor(previous[0],previous[1],previous[2],previous[3]);
        if (!enabled) glDisable(GL_SCISSOR_TEST);
    }
}
