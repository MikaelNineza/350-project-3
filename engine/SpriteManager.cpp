#include "SpriteManager.h"

#include <algorithm>
#include <SFML/Graphics/Image.hpp>
namespace ECSEngine {

const sf::Vector2u kBinSize = {2048, 2048};
const size_t kPadding = 2;

SpriteManager::SpriteManager() : mTexture(kBinSize), mRowMinY(0), mRowMaxY(0), mColMinX(0) {
}

// Returns a new image which pages the given img with *pixels* pixels on each side.
// The colour of new border pixels are taken by sampling the closest valid pixel in the original
// image.
//
// NOTE: a production implementation might also support other edge wrapping behaviors, like cycling
// around to the other side of the texture. See https://learnopengl.com/Getting-started/Textures
// Our implementation corresponds to GL_CLAMP_TO_EDGE
sf::Image SpriteManager::padImage(const sf::Image& img) {
    sf::Vector2u newDims(img.getSize().x + 2*kPadding, img.getSize().y + 2*kPadding);
    sf::Image newImage(newDims, sf::Color::Transparent);

    int maxX = static_cast<int>(img.getSize().x) - 1;
    int maxY = static_cast<int>(img.getSize().y) - 1;
    int p = static_cast<int>(kPadding);
    for (int y = 0; y < static_cast<int>(newDims.y); ++y) {
        for (int x = 0; x < static_cast<int>(newDims.x); ++x) {
            int relX = std::clamp(x - p, 0, maxX);
            int relY = std::clamp(y - p, 0, maxY);

            sf::Color color = img.getPixel({static_cast<unsigned int>(relX), static_cast<unsigned int>(relY)});
            newImage.setPixel({static_cast<unsigned int>(x), static_cast<unsigned int>(y)}, color);
        }
    }
    return newImage;
};

std::pair<bool, sf::Vector2i> SpriteManager::pack(const sf::Vector2i& rectSize) {
        if (rectSize.x > static_cast<int>(kBinSize.x) || rectSize.y > static_cast<int>(kBinSize.y)) {
            return {false, {}};
        }

        if (rectSize.x + mColMinX > static_cast<int>(kBinSize.x)) {
            mColMinX = 0;
            mRowMinY = mRowMaxY;
        }
        
        if (rectSize.y + mRowMinY > static_cast<int>(kBinSize.y)) {
            return {false, {}};
        }

        sf::Vector2i position(mColMinX, mRowMinY);
        mColMinX += rectSize.x;
        mRowMaxY = std::max(mRowMaxY, mRowMinY + static_cast<int>(rectSize.y));
        return {true, position};
}



SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    const sf::IntRect sourceRect2({static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, 
        {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)});
    
    const std::string key = texturePath + ", " + std::to_string(sourceRect2.position.x) + ", " +
        std::to_string(sourceRect2.position.y) + ", " + std::to_string(sourceRect2.size.x) + ", "
        + std::to_string(sourceRect2.size.y);

    if (mSpriteMap.find(key) != mSpriteMap.end()) {
        return mSpriteMap[key];
    }

    sf::Image temp;
    if (!temp.loadFromFile(texturePath)) {
        assert(false && "Could not load image filepath");
    }

    sf::Image temp2(sf::Vector2u(sourceRect2.size));
    if (!temp2.copy(temp, {0, 0}, sourceRect2)) {
        assert(false && "Could not load image filepath");
    }

    sf::Image img = padImage(temp2);

    auto [canPack, position] = pack(sf::Vector2i(img.getSize()));
    if (!canPack) {
        assert(false && "Could not pack");
    }

    mTexture.update(img, sf::Vector2u(position));
    sf::Sprite sprite(mTexture);
    sprite.setTextureRect(sf::IntRect(position + sf::Vector2i(kPadding, kPadding), sourceRect2.size));
    mSprites.emplace_back(sprite);

    mSpriteMap[key] = mSprites.size() - 1;
    return mSprites.size() - 1;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    assert(mSprites.size() > id);
    return mSprites[id];
}

void SpriteManager::CreateSprite(SpriteID id, Rect& windowBounds, sf::Color color, bool mirror) {
    Point2D topLeft = windowBounds.topLeft;
    Point2D bottomRight = {topLeft.x + windowBounds.width, topLeft.y + windowBounds.height};
    // since we know know location and size, no need for transform
    sf::FloatRect textureBounds(GetSprite(id).getTextureRect());
    float top = textureBounds.position.y;
    float bottom = textureBounds.position.y + textureBounds.size.y;
    float left;
    float right;
    if (mirror) {
        left = textureBounds.position.x + textureBounds.size.x;
        right = textureBounds.position.x;
    } else {
        left = textureBounds.position.x;
        right = textureBounds.position.x + textureBounds.size.x;
    }

    mVertices.append({{topLeft.x, topLeft.y}, color, {left, top}});
    mVertices.append({{topLeft.x, bottomRight.y}, color, {left, bottom}});
    mVertices.append({{bottomRight.x, topLeft.y}, color, {right, top}});
    mVertices.append({{bottomRight.x, topLeft.y}, color, {right, top}});
    mVertices.append({{topLeft.x, bottomRight.y}, color, {left, bottom}});
    mVertices.append({{bottomRight.x, bottomRight.y}, color, {right, bottom}});
}

void SpriteManager::draw(sf::RenderTarget& target, sf::Shader *shader) {
    sf::RenderStates states;
    states.texture = &mTexture;
    states.shader = shader;
    target.draw(mVertices, states);
    mVertices.clear();
}

}  // namespace ECSEngine
