#pragma once
#include <SFML/Graphics.hpp>

// Keep painter order. Only consecutive sprites sharing a texture can be merged.
class SpriteBatch {
    sf::RenderTarget& target;
    sf::VertexArray& vertices;
    const sf::Texture* texture = nullptr;
public:
    SpriteBatch(sf::RenderTarget& out, sf::VertexArray& storage)
        : target(out), vertices(storage) {
        vertices.clear();
        vertices.setPrimitiveType(sf::Quads);
    }
    SpriteBatch(const SpriteBatch&) = delete;
    SpriteBatch& operator=(const SpriteBatch&) = delete;
    ~SpriteBatch() { flush(); }

    void flush() {
        if (!vertices.getVertexCount()) return;
        target.draw(vertices,texture);
        vertices.clear();
    }

    void draw(const sf::Sprite& sprite) {
        if (texture != sprite.getTexture()) {
            flush();
            texture = sprite.getTexture();
        }
        appendQuad(vertices,sprite);
    }

    // Also used for geometry cached between frames, with a single atlas.
    static void appendQuad(sf::VertexArray& vertices,const sf::Sprite& sprite) {
        const auto& transform = sprite.getTransform();
        const auto r = sprite.getTextureRect();
        const auto color = sprite.getColor();
        const auto corner = [&](int x, int y) {
            vertices.append({transform.transformPoint(float(std::abs(x)),float(std::abs(y))),
                             color,{float(r.left+x),float(r.top+y)}});
        };
        corner(0,0);
        corner(0,r.height);
        corner(r.width,r.height);
        corner(r.width,0);
    }

    void draw(const sf::Drawable& other) {
        flush();
        target.draw(other);
    }
};
