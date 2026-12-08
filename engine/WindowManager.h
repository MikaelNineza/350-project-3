#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

/// Owns the game window and the camera that maps world space to window space.
///
/// In an ECSEngine there is one WindowManager per scene, plus one inside the
/// engine that creates the window. All of them share the same
/// sf::RenderWindow, but each has its OWN camera. Get the current scene's
/// from SceneView::GetWindowManager(). It lives as long as that scene.
///
/// Coordinate systems:
///  - Window (screen) space: pixels, origin at the window's top-left, +y down.
///  - World space: game units, +y down. The camera is described by the world
///    point at the centre of the window (GetWorldCenter) and the number of
///    world units per window pixel (GetWorldScale; 1.0 = no zoom).
///  All Rect/Point2D arguments below say which space they are in.
///
/// All camera setters take effect immediately for later conversions. Nothing
/// is cached, so changing the camera mid-frame changes how the rest of the
/// frame is drawn.
class WindowManager {
public:
    /// Opens a window of `width` x `height` pixels with the given title.
    /// The camera starts centred on (width/2, height/2) with scale 1, so at
    /// first world space and window space are the same.
    WindowManager(unsigned int width, unsigned int height, const std::string& title); // for the engine to create a window
    /// Shares an existing window (takes a share of its ownership). The camera
    /// starts centred on the window with scale 1. Used to give each scene
    /// its own camera on the engine's window.
    WindowManager(std::shared_ptr<sf::RenderWindow> window); // scenes share the engines window
    ~WindowManager() = default;

    /// Shared handle to the SFML window.
    ///
    /// Ownership is shared: the returned shared_ptr keeps the sf::RenderWindow
    /// object alive even after the WindowManager is destroyed. However, the
    /// engine CLOSES the window in ~ECSEngine(), so a handle that outlives the
    /// engine refers to a closed window and is only useful for querying it.
    /// Systems should take a fresh copy in each Run() (as SpriteSystem does)
    /// rather than storing one.
    ///
    /// Do not call clear(), display() or close() on it from a system: the
    /// engine clears the window before running the top scene and displays it
    /// afterwards. Closing it ends ECSEngine::Run().
    std::shared_ptr<sf::RenderWindow> GetWindow() const;
    /// The window's area in window space: {(0,0), width, height}. Returned by value.
    Rect GetWindowBounds() const;

    /// Moves the camera so that world point `worldPt` appears at window
    /// point `screenPt`. The scale is unchanged.
    void SetCamera(const Point2D& worldPt, const Point2D& screenPt);
    /// Moves the camera so that `worldCenter` (world space) is at the window centre.
    void SetWorldCenter(const Point2D& worldCenter);
    /// Fits the camera to `worldCameraRect` (world space). The rect's centre
    /// becomes the window centre, and its width fills the window width. The
    /// visible height follows from the window's aspect ratio, not from
    /// worldCameraRect.height.
    void SetWorldRect(const Rect& worldCameraRect);
    /// Sets the zoom in world units per window pixel. Must be > 0 (not
    /// checked; 0 makes every conversion divide by zero). Values > 1 zoom out.
    void SetWorldScale(float worldUnitsPerPixel);
    /// World point currently at the window centre.
    Point2D GetWorldCenter() const;
    /// Current world units per window pixel.
    float GetWorldScale() const;

    /// Converts a length (not a position) between the two spaces.
    ///
    /// `parallax` (> 0) is the depth of a layer, as used by
    /// SpriteComponent::layer. The layer is drawn as if the zoom were
    /// GetWorldScale() * parallax, around the same camera centre. So 1 is the
    /// normal gameplay layer. Values > 1 look farther away: they are drawn
    /// smaller and scroll more slowly. Values < 1 look closer. There is no
    /// parallax parameter for WindowToWorld (it assumes 1).
    float WindowToWorld(float x) const;
    float WorldToWindow(float x, float parallax = 1.f) const;
    /// Converts rects and points between the two spaces using the current camera.
    /// All return by value. Rects keep their top-left corner as the anchor.
    Rect WindowToWorld(const Rect& rect) const;
    Rect WorldToWindow(const Rect& rect, float parallax = 1.f) const;
    Point2D WorldToWindow(const Point2D& pt, float parallax = 1.f) const;
    Point2D WindowToWorld(const Point2D& pt) const;

    /// Draws a filled (DebugDrawRect) or outlined (DebugFrameRect) rectangle.
    /// `r` is in WORLD space and is converted using the current camera.
    /// Colour components are 0-255. The shape goes into the window's back
    /// buffer, so it only appears when the window is next displayed. The
    /// engine clears the window before running the top scene's systems and
    /// displays it after them, so call these from inside a system. Shapes
    /// are drawn on top of whatever was drawn earlier in the frame, so call
    /// them after SpriteSystem to draw over the sprites (as ScoreSystem does).
    /// To draw in window space, convert first with WindowToWorld(rect).
    void DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha = 255);
    void DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha = 255);
    
    /// Current window size in pixels as (width, height).
    Point2D GetWindowSize() const;

private:
    std::shared_ptr<sf::RenderWindow> mWindow;
    Point2D mViewCenterWorld;   // [world] point at the window centre
    float mWorldUnitsPerPixel;  // zoom: world units per window pixel
};

}  // namespace ECSEngine
