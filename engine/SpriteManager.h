#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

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

private:
    sf::Texture mTexture;
    int mRowMinY, mRowMaxY, mColMinX;
    std::unordered_map<std::string, SpriteID> mSpriteMap; 
    std::vector<sf::Sprite> mSprites;                        // indexed by SpriteID
};

}  // namespace ECSEngine
