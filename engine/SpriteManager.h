#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace ECSEngine {

/// Handle to a registered sprite: an index into the SpriteManager.
///
/// It is a plain number, valid for the whole lifetime of the engine that
/// issued it, in every scene. Sprites can never be unregistered, so a
/// SpriteID never goes stale while the engine exists. Store it freely in
/// components (SpriteComponent::textureID, Animation::sprites, ...).
using SpriteID = size_t;

/// Owns every image the game draws, packed into ONE texture atlas, and batches
/// sprites so that each frame needs only a few draw calls.
///
/// In an ECSEngine, the engine owns the single SpriteManager. Get it from
/// EngineView::GetSpriteManager(). It lives exactly as long as the engine and
/// is shared by all scenes.
///
/// Usage:
///   // setup (when building a scene):
///   SpriteID star = engine.GetSpriteManager().RegisterTexture(
///       "assets/tiles.png", Rect{Point2D(640, 320), 64, 64});
///   spriteComponent.textureID = star;
///   // drawing is done by SpriteSystem; games rarely call the rest.
///
/// Ownership / lifetime terms:
///  - The atlas is one 2048 x 2048 sf::Texture owned by the manager. Each
///    registered image is copied into it, with 2 px of edge padding on every
///    side. The source file is not kept open, and the decoded image is freed
///    after the copy.
///  - Atlas space is never freed. Sprites cannot be unregistered, and popping
///    a scene does not free the sprites it registered. Registering the same
///    (file, rectangle) again is free (see RegisterTexture), so re-creating a
///    scene does not use more space.
///  - SpriteIDs are valid for the lifetime of the engine.
///  - REFERENCES returned by GetSprite() are NOT stable (see GetSprite()).
///
/// Thread safety: none.
class SpriteManager {
public:
    /// Creates the empty 2048 x 2048 atlas on the GPU.
    /// @throws sf::Exception if the GPU cannot create a texture that size.
    /// Games do not construct one: use the engine's (EngineView::GetSpriteManager()).
    SpriteManager();
    ~SpriteManager() = default;

    /// Loads the `sourceRect` part of the image at `texturePath` into the
    /// atlas and returns a SpriteID for it.
    ///
    /// @param texturePath  Image file readable by SFML (png, jpg, bmp, ...).
    /// @param sourceRect   Pixel rectangle of the file to use. Its coordinates
    ///                     are truncated to integers. It must lie inside the
    ///                     image.
    /// @return  A SpriteID valid for the lifetime of the engine.
    ///
    /// Duplicates: the (texturePath, rounded sourceRect) pair is the key. If
    /// it was registered before, the existing SpriteID is returned without
    /// touching the disk or the atlas. The same rectangle under a different
    /// path string (e.g. "a/../x.png" vs "x.png") counts as a NEW sprite.
    ///
    /// Cost: a new key re-reads and decodes the whole image file each time,
    /// even when other rectangles of the same file were already registered.
    /// Register sprites while building a scene, not every frame.
    ///
    /// Errors: if the file cannot be read, the rectangle is outside the image,
    /// or the atlas is full, debug builds stop on an assert. In release
    /// builds (NDEBUG) the result is NOT usable: the call still returns an id,
    /// but its pixels are wrong and it may overwrite part of the atlas.
    ///
    /// Invalidates: every sf::Sprite& previously returned by GetSprite().
    /// SpriteIDs and the GetTexture() reference are not affected.
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);

    /// The sf::Sprite that describes where sprite `id` sits in the atlas.
    /// Mostly for engine use; draw through SpriteComponent instead.
    ///
    /// Precondition: `id` came from this manager's RegisterTexture()
    /// (asserted).
    ///
    /// The reference points into an internal std::vector. It is only valid
    /// until the next RegisterTexture() call, which may reallocate that vector.
    /// Use it right away and do not store it. If you modify the sprite (e.g.
    /// setTextureRect), later batched draws of that SpriteID use the change.
    sf::Sprite &GetSprite(SpriteID id);

    /// The atlas texture itself. The reference is valid for the lifetime of
    /// the manager (the engine). Its pixels change whenever a new sprite is
    /// registered. Do not modify it directly, or registered sprites will draw
    /// wrong.
    sf::Texture &GetTexture() {return mTexture; }

    /// INTERNAL helper of RegisterTexture(), public only for testing. Returns
    /// a copy of `img` with 2 px added on every side, filled by repeating the
    /// nearest edge pixel (like GL_CLAMP_TO_EDGE). This stops neighbouring
    /// atlas entries from bleeding into each other when scaled. Does not
    /// change the manager.
    sf::Image padImage(const sf::Image& img);

    /// INTERNAL helper of RegisterTexture(): reserves a `rectSize` area in the
    /// atlas using simple row ("shelf") packing.
    ///
    /// Do not call this directly: it permanently reserves atlas space, and
    /// nothing is put there.
    ///
    /// @return {true, top-left position} on success, or {false, (0,0)} if the
    ///         rectangle does not fit in the space that is left.
    std::pair<bool, sf::Vector2i> pack(const sf::Vector2i& rectSize);

    /// Queues sprite `id` to be drawn at `bounds` in the next draw() call.
    ///
    /// @param id      A SpriteID from RegisterTexture() (asserted).
    /// @param bounds  Destination rectangle in WINDOW (pixel) space. Convert
    ///                world rects with WindowManager::WorldToWindow() first.
    ///                Read only; it is copied into the batch.
    /// @param color   Multiplied with the texture (White = unchanged; the
    ///                alpha channel fades the sprite).
    /// @param mirror  Flip the image horizontally.
    ///
    /// Nothing is drawn until draw() is called. Queued sprites are drawn in
    /// the order they were queued (later on top).
    void CreateSprite(SpriteID id, Rect& bounds, sf::Color color, bool mirror);

    /// Draws every sprite queued by CreateSprite() since the last draw() in
    /// ONE draw call, then empties the queue.
    ///
    /// @param target  Where to draw, normally the window from
    ///                SceneView::GetWindowManager().GetWindow().
    /// @param shader  Fragment shader for the whole batch, or nullptr for
    ///                none. Borrowed only for the duration of this call: the
    ///                manager does not keep it. Typically from
    ///                ShaderManager::GetShader().
    ///
    /// To use different shaders, call draw() once per shader group (SpriteSystem
    /// does this automatically).
    void draw(sf::RenderTarget& target, sf::Shader *shader);

private:
    sf::Texture mTexture;                                  // the atlas
    int mRowMinY, mRowMaxY, mColMinX;                      // shelf packer state
    std::unordered_map<std::string, SpriteID> mSpriteMap;  // "path, x, y, w, h" -> id
    std::vector<sf::Sprite> mSprites;                      // indexed by SpriteID
    sf::VertexArray mVertices{sf::PrimitiveType::Triangles};  // pending batch
};

}  // namespace ECSEngine
