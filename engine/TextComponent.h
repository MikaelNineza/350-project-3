#pragma once

#include <string>

#include "MathUtil.h"

namespace ECSEngine {
/// A line of text drawn by TextSystem, using the font that TextSystem was
/// created with. Needs no other components. Text is drawn in WINDOW space and
/// ignores the camera.
struct TextComponent {
    std::string text;   ///< What to draw. Owned by the component (copied in).
    unsigned int size;  ///< Character size in pixels.
    Point2D position;   ///< [window] x = horizontal CENTRE of the text, y = top.
};
}
