#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace ECSEngine {

using SpriteID = size_t;

class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite &GetSprite(SpriteID id);
    sf::Texture &GetTexture() {return mTexture; }
    sf::Image padImage(const sf::Image& img);
    std::pair<bool, sf::Vector2i> pack(const sf::Vector2i& rectSize);
    void CreateSprite(SpriteID id, Rect& bounds, sf::Color color, bool mirror);
    void draw(sf::RenderTarget& target, sf::Shader *shader);

private:
    sf::Texture mTexture;
    int mRowMinY, mRowMaxY, mColMinX;
    std::unordered_map<std::string, SpriteID> mSpriteMap; 
    std::vector<sf::Sprite> mSprites;
    sf::VertexArray mVertices{sf::PrimitiveType::Triangles};
};

}  // namespace ECSEngine
