#pragma once

#include <string>

#include "MathUtil.h"

namespace ECSEngine {
struct TextComponent {
    std::string text;
    unsigned int size;
    Point2D position;
};
}
