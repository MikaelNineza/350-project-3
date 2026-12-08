#ifndef MATHUTIL_H
#define MATHUTIL_H

#include <cassert>
#include <iostream>

namespace ECSEngine {

#include <cstdio>

/// Small value types for 2D geometry. All are plain values: copy them freely.
/// Which coordinate space a value is in (world or window) is given by the API
/// that takes or returns it. In both spaces +y points DOWN.

/// A 2D point or vector. Operators are component-wise; `*` and `/` with a
/// float scale both components. Dividing by a Point2D asserts that neither
/// component is 0.
struct Point2D {
    float x, y;
    Point2D(float x = 0, float y = 0) : x(x), y(y) {}
    Point2D(int x, int y) : x(x), y(y) {}
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Point2D& p) {
    os << "(" << p.x << ", " << p.y << ")";
    return os;
}

[[maybe_unused]] static Point2D operator*(const Point2D& lhs, float number) {
    return Point2D(number * lhs.x, number * lhs.y);
}

[[maybe_unused]] static Point2D operator*(float number, const Point2D& rhs) {
    return Point2D(number * rhs.x, number * rhs.y);
}

[[maybe_unused]] static Point2D operator/(const Point2D& lhs, float number) {
    return Point2D(lhs.x / number, lhs.y / number);
}

[[maybe_unused]] static Point2D operator*(const Point2D& a, const Point2D& b) {
    return Point2D(a.x * b.x, a.y * b.y);
}

[[maybe_unused]] static Point2D operator/(const Point2D& a, const Point2D& b) {
    assert(b.x != 0);
    assert(b.y != 0);
    return Point2D(a.x / b.x, a.y / b.y);
}

[[maybe_unused]] static Point2D operator+(const Point2D& a, const Point2D& b) {
    return Point2D(a.x + b.x, a.y + b.y);
}

[[maybe_unused]] static Point2D operator-(const Point2D& a, const Point2D& b) {
    return Point2D(a.x - b.x, a.y - b.y);
}

/// A line segment from p1 to p2.
struct Line {
    Point2D p1, p2;

    Line(Point2D p1 = {0, 0}, Point2D p2 = {0, 0}) : p1(p1), p2(p2) {}
    Line(float x1, float y1, float x2, float y2) : p1(x1, y1), p2(x2, y2) {}
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Line& l) {
    os << "L{" << l.p1 << ", " << l.p2 << "}";
    return os;
}

/// A circle.
struct Circle {
    Point2D center;
    float radius;

    Circle(Point2D c = {0, 0}, float r = 0) : center(c), radius(r) {}
    Circle(float x, float y, float r) : center(x, y), radius(r) {}
};

/// An axis-aligned rectangle. Width and height should be >= 0.
/// Aggregate: initialise with Rect{Point2D(x, y), w, h}.
struct Rect {
    Point2D topLeft;      ///< Smallest x and y (top-left, since +y is down).
    float width, height;
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Rect& r) {
    os << "R{" << r.topLeft << ", " << r.width << "x" << r.height << "}";
    return os;
}

}  // namespace ECSEngine

#endif  // MATHUTIL_H
