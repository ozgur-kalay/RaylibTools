#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <ostream>
#include "raylib.h"

// Conventions
// - Screen space like raylib: +x right, +y DOWN, so up() is (0, -1).
// - Angles are in radians. Positive rotation is clockwise on screen (because +y is down).
// - Rects are x, y = top-left corner plus width/height (same layout as raylib Rectangle).
// - Requires C++17.

struct Vect2f;
struct Recti;

// ============================================================================
// Vect2i
// ============================================================================
struct Vect2i
{
    int x = 0, y = 0;

    // ---- Constants ---------------------------------------------------------
    static constexpr Vect2i zero()  { return {0, 0}; }
    static constexpr Vect2i one()   { return {1, 1}; }
    static constexpr Vect2i left()  { return {-1, 0}; }
    static constexpr Vect2i right() { return {1, 0}; }
    static constexpr Vect2i up()    { return {0, -1}; }
    static constexpr Vect2i down()  { return {0, 1}; }

    // ---- Comparison --------------------------------------------------------
    friend constexpr bool operator==(Vect2i a, Vect2i b) { return a.x == b.x && a.y == b.y; }
    friend constexpr bool operator!=(Vect2i a, Vect2i b) { return !(a == b); }
    // Row-major ordering, so Vect2i can be a key in std::map / std::set.
    friend constexpr bool operator<(Vect2i a, Vect2i b)  { return a.y < b.y || (a.y == b.y && a.x < b.x); }
    friend constexpr bool operator>(Vect2i a, Vect2i b)  { return b < a; }
    friend constexpr bool operator<=(Vect2i a, Vect2i b) { return !(b < a); }
    friend constexpr bool operator>=(Vect2i a, Vect2i b) { return !(a < b); }

    // ---- Unary -------------------------------------------------------------
    constexpr Vect2i operator+() const { return *this; }
    constexpr Vect2i operator-() const { return {-x, -y}; }

    // ---- Compound assignment -----------------------------------------------
    constexpr Vect2i& operator+=(Vect2i o) { x += o.x; y += o.y; return *this; }
    constexpr Vect2i& operator-=(Vect2i o) { x -= o.x; y -= o.y; return *this; }
    constexpr Vect2i& operator*=(Vect2i o) { x *= o.x; y *= o.y; return *this; }
    constexpr Vect2i& operator/=(Vect2i o) { x /= o.x; y /= o.y; return *this; }
    constexpr Vect2i& operator+=(int s)    { x += s; y += s; return *this; }
    constexpr Vect2i& operator-=(int s)    { x -= s; y -= s; return *this; }
    constexpr Vect2i& operator*=(int s)    { x *= s; y *= s; return *this; }
    constexpr Vect2i& operator/=(int s)    { x /= s; y /= s; return *this; }
    constexpr Vect2i& operator%=(int s)    { x %= s; y %= s; return *this; }

    // ---- Binary (component-wise and scalar) --------------------------------
    friend constexpr Vect2i operator+(Vect2i a, Vect2i b) { return a += b; }
    friend constexpr Vect2i operator-(Vect2i a, Vect2i b) { return a -= b; }
    friend constexpr Vect2i operator*(Vect2i a, Vect2i b) { return a *= b; }
    friend constexpr Vect2i operator/(Vect2i a, Vect2i b) { return a /= b; }
    friend constexpr Vect2i operator+(Vect2i a, int s)    { return a += s; }
    friend constexpr Vect2i operator-(Vect2i a, int s)    { return a -= s; }
    friend constexpr Vect2i operator*(Vect2i a, int s)    { return a *= s; }
    friend constexpr Vect2i operator*(int s, Vect2i a)    { return a *= s; }
    friend constexpr Vect2i operator/(Vect2i a, int s)    { return a /= s; }
    friend constexpr Vect2i operator%(Vect2i a, int s)    { return a %= s; }

    // ---- Helpers -----------------------------------------------------------
    constexpr bool isZero() const                       { return x == 0 && y == 0; }
    constexpr int lengthSq() const                      { return x * x + y * y; }
    float length() const                                { return std::sqrt(static_cast<float>(lengthSq())); }
    constexpr int manhattan() const                     { return (x < 0 ? -x : x) + (y < 0 ? -y : y); }
    constexpr int dot(Vect2i o) const                   { return x * o.x + y * o.y; }
    constexpr int cross(Vect2i o) const                 { return x * o.y - y * o.x; }
    constexpr int distanceSq(Vect2i o) const            { return (o - *this).lengthSq(); }
    float distance(Vect2i o) const                      { return (o - *this).length(); }
    constexpr int manhattanDistance(Vect2i o) const     { return (o - *this).manhattan(); }
    constexpr Vect2i abs() const                        { return {x < 0 ? -x : x, y < 0 ? -y : y}; }
    constexpr Vect2i perpendicular() const              { return {-y, x}; }
    constexpr Vect2i clamped(Vect2i lo, Vect2i hi) const { return {std::clamp(x, lo.x, hi.x), std::clamp(y, lo.y, hi.y)}; }
    static constexpr Vect2i min(Vect2i a, Vect2i b)     { return {std::min(a.x, b.x), std::min(a.y, b.y)}; }
    static constexpr Vect2i max(Vect2i a, Vect2i b)     { return {std::max(a.x, b.x), std::max(a.y, b.y)}; }

    // ---- Conversion --------------------------------------------------------
    constexpr Vect2f toFloat() const; // defined after Vect2f
    constexpr Vector2 toVector2() const { return {static_cast<float>(x), static_cast<float>(y)}; }
    // Truncates toward zero, like a C cast.
    static constexpr Vect2i fromVector2(Vector2 v) { return {static_cast<int>(v.x), static_cast<int>(v.y)}; }

    friend std::ostream& operator<<(std::ostream& os, Vect2i v) { return os << '(' << v.x << ',' << v.y << ')'; }
};

// ============================================================================
// Vect2f
// ============================================================================
struct Vect2f
{
    float x = 0.0f, y = 0.0f;

    // ---- Constants ---------------------------------------------------------
    static constexpr Vect2f zero()  { return {0.0f, 0.0f}; }
    static constexpr Vect2f one()   { return {1.0f, 1.0f}; }
    static constexpr Vect2f left()  { return {-1.0f, 0.0f}; }
    static constexpr Vect2f right() { return {1.0f, 0.0f}; }
    static constexpr Vect2f up()    { return {0.0f, -1.0f}; }
    static constexpr Vect2f down()  { return {0.0f, 1.0f}; }

    // ---- Comparison --------------------------------------------------------
    // Exact comparison. For results of calculations, prefer nearlyEqual().
    friend constexpr bool operator==(Vect2f a, Vect2f b) { return a.x == b.x && a.y == b.y; }
    friend constexpr bool operator!=(Vect2f a, Vect2f b) { return !(a == b); }
    bool nearlyEqual(Vect2f o, float eps = 1e-5f) const  { return std::fabs(x - o.x) <= eps && std::fabs(y - o.y) <= eps; }

    // ---- Unary -------------------------------------------------------------
    constexpr Vect2f operator+() const { return *this; }
    constexpr Vect2f operator-() const { return {-x, -y}; }

    // ---- Compound assignment -----------------------------------------------
    constexpr Vect2f& operator+=(Vect2f o) { x += o.x; y += o.y; return *this; }
    constexpr Vect2f& operator-=(Vect2f o) { x -= o.x; y -= o.y; return *this; }
    constexpr Vect2f& operator*=(Vect2f o) { x *= o.x; y *= o.y; return *this; }
    constexpr Vect2f& operator/=(Vect2f o) { x /= o.x; y /= o.y; return *this; }
    constexpr Vect2f& operator+=(float s)  { x += s; y += s; return *this; }
    constexpr Vect2f& operator-=(float s)  { x -= s; y -= s; return *this; }
    constexpr Vect2f& operator*=(float s)  { x *= s; y *= s; return *this; }
    constexpr Vect2f& operator/=(float s)  { x /= s; y /= s; return *this; }

    // ---- Binary (component-wise and scalar) --------------------------------
    friend constexpr Vect2f operator+(Vect2f a, Vect2f b) { return a += b; }
    friend constexpr Vect2f operator-(Vect2f a, Vect2f b) { return a -= b; }
    friend constexpr Vect2f operator*(Vect2f a, Vect2f b) { return a *= b; }
    friend constexpr Vect2f operator/(Vect2f a, Vect2f b) { return a /= b; }
    friend constexpr Vect2f operator+(Vect2f a, float s)  { return a += s; }
    friend constexpr Vect2f operator-(Vect2f a, float s)  { return a -= s; }
    friend constexpr Vect2f operator*(Vect2f a, float s)  { return a *= s; }
    friend constexpr Vect2f operator*(float s, Vect2f a)  { return a *= s; }
    friend constexpr Vect2f operator/(Vect2f a, float s)  { return a /= s; }

    // ---- Helpers -----------------------------------------------------------
    constexpr bool isZero() const              { return x == 0.0f && y == 0.0f; }
    constexpr float lengthSq() const           { return x * x + y * y; }
    float length() const                       { return std::sqrt(lengthSq()); }
    constexpr float dot(Vect2f o) const        { return x * o.x + y * o.y; }
    constexpr float cross(Vect2f o) const      { return x * o.y - y * o.x; }
    constexpr float distanceSq(Vect2f o) const { return (o - *this).lengthSq(); }
    float distance(Vect2f o) const             { return (o - *this).length(); }
    float angle() const                        { return std::atan2(y, x); }
    constexpr Vect2f perpendicular() const     { return {-y, x}; }
    Vect2f abs() const                         { return {std::fabs(x), std::fabs(y)}; }

    // Unit vector in the same direction, or zero if this is zero.
    Vect2f normalized() const
    {
        float len = length();
        return len > 0.0f ? *this / len : zero();
    }

    Vect2f rotated(float radians) const
    {
        float c = std::cos(radians), s = std::sin(radians);
        return {x * c - y * s, x * s + y * c};
    }

    static Vect2f fromAngle(float radians, float length = 1.0f)
    {
        return {std::cos(radians) * length, std::sin(radians) * length};
    }

    // Same direction, length capped at maxLength.
    Vect2f clampedLength(float maxLength) const
    {
        float lsq = lengthSq();
        if (lsq > maxLength * maxLength && lsq > 0.0f) return *this * (maxLength / std::sqrt(lsq));
        return *this;
    }

    // Moves toward target by at most maxDelta, without overshooting.
    Vect2f moveTowards(Vect2f target, float maxDelta) const
    {
        Vect2f d = target - *this;
        float dist = d.length();
        if (dist <= maxDelta || dist == 0.0f) return target;
        return *this + d * (maxDelta / dist);
    }

    constexpr Vect2f lerp(Vect2f target, float t) const { return *this + (target - *this) * t; }
    // normal must be unit length.
    constexpr Vect2f reflect(Vect2f normal) const       { return *this - normal * (2.0f * dot(normal)); }
    constexpr Vect2f clamped(Vect2f lo, Vect2f hi) const { return {std::clamp(x, lo.x, hi.x), std::clamp(y, lo.y, hi.y)}; }
    static constexpr Vect2f min(Vect2f a, Vect2f b)     { return {std::min(a.x, b.x), std::min(a.y, b.y)}; }
    static constexpr Vect2f max(Vect2f a, Vect2f b)     { return {std::max(a.x, b.x), std::max(a.y, b.y)}; }

    // ---- Conversion --------------------------------------------------------
    constexpr Vect2i toInt() const { return {static_cast<int>(x), static_cast<int>(y)}; } // truncates toward zero
    Vect2i rounded() const         { return {static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y))}; }
    Vect2i floored() const         { return {static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))}; }
    constexpr Vector2 toVector2() const            { return {x, y}; }
    static constexpr Vect2f fromVector2(Vector2 v) { return {v.x, v.y}; }

    friend std::ostream& operator<<(std::ostream& os, Vect2f v) { return os << '(' << v.x << ',' << v.y << ')'; }
};

constexpr Vect2f Vect2i::toFloat() const { return {static_cast<float>(x), static_cast<float>(y)}; }

// ============================================================================
// Rectf
// ============================================================================
struct Rectf
{
    float x = 0.0f, y = 0.0f, width = 0.0f, height = 0.0f;

    // ---- Construction ------------------------------------------------------
    static constexpr Rectf fromPosSize(Vect2f pos, Vect2f size)   { return {pos.x, pos.y, size.x, size.y}; }
    static constexpr Rectf fromCenter(Vect2f center, Vect2f size) { return {center.x - size.x * 0.5f, center.y - size.y * 0.5f, size.x, size.y}; }
    // Smallest rect spanning both points, in any order.
    static constexpr Rectf fromPoints(Vect2f a, Vect2f b)
    {
        Vect2f lo = Vect2f::min(a, b), hi = Vect2f::max(a, b);
        return {lo.x, lo.y, hi.x - lo.x, hi.y - lo.y};
    }

    // ---- Comparison --------------------------------------------------------
    friend constexpr bool operator==(const Rectf& a, const Rectf& b) { return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height; }
    friend constexpr bool operator!=(const Rectf& a, const Rectf& b) { return !(a == b); }

    // ---- Edges and points --------------------------------------------------
    constexpr float left() const          { return x; }
    constexpr float right() const         { return x + width; }
    constexpr float top() const           { return y; }
    constexpr float bottom() const        { return y + height; }
    constexpr Vect2f position() const     { return {x, y}; }
    constexpr Vect2f size() const         { return {width, height}; }
    constexpr Vect2f center() const       { return {x + width * 0.5f, y + height * 0.5f}; }
    constexpr Vect2f topLeft() const      { return {left(), top()}; }
    constexpr Vect2f topRight() const     { return {right(), top()}; }
    constexpr Vect2f bottomLeft() const   { return {left(), bottom()}; }
    constexpr Vect2f bottomRight() const  { return {right(), bottom()}; }
    constexpr float area() const          { return width * height; }
    constexpr bool isEmpty() const        { return width <= 0.0f || height <= 0.0f; }

    // ---- Tests (same edge rules as raylib CheckCollisionPointRec / CheckCollisionRecs)
    constexpr bool contains(Vect2f p) const        { return p.x >= x && p.x < right() && p.y >= y && p.y < bottom(); }
    constexpr bool contains(const Rectf& r) const  { return r.x >= x && r.right() <= right() && r.y >= y && r.bottom() <= bottom(); }
    constexpr bool intersects(const Rectf& r) const { return x < r.right() && right() > r.x && y < r.bottom() && bottom() > r.y; }

    // Overlapping area, or an empty rect if they don't overlap.
    constexpr Rectf intersection(const Rectf& r) const
    {
        float l = std::max(x, r.x), t = std::max(y, r.y);
        float rr = std::min(right(), r.right()), b = std::min(bottom(), r.bottom());
        if (rr <= l || b <= t) return {};
        return {l, t, rr - l, b - t};
    }

    // Smallest rect containing both.
    constexpr Rectf united(const Rectf& r) const
    {
        float l = std::min(x, r.x), t = std::min(y, r.y);
        return {l, t, std::max(right(), r.right()) - l, std::max(bottom(), r.bottom()) - t};
    }

    // Closest point inside the rect to p.
    constexpr Vect2f clampPoint(Vect2f p) const { return {std::clamp(p.x, x, right()), std::clamp(p.y, y, bottom())}; }

    // ---- Transforms --------------------------------------------------------
    constexpr Rectf moved(Vect2f offset) const  { return {x + offset.x, y + offset.y, width, height}; }
    // Grows by amount on every side (negative shrinks).
    constexpr Rectf expanded(float amount) const  { return {x - amount, y - amount, width + amount * 2.0f, height + amount * 2.0f}; }
    constexpr Rectf expanded(Vect2f amount) const { return {x - amount.x, y - amount.y, width + amount.x * 2.0f, height + amount.y * 2.0f}; }

    // ---- Conversion --------------------------------------------------------
    constexpr Recti toInt() const; // defined after Recti; truncates toward zero
    constexpr Rectangle toRectangle() const             { return {x, y, width, height}; }
    static constexpr Rectf fromRectangle(Rectangle r)   { return {r.x, r.y, r.width, r.height}; }

    friend std::ostream& operator<<(std::ostream& os, const Rectf& r)
    {
        return os << '[' << r.x << ',' << r.y << ' ' << r.width << 'x' << r.height << ']';
    }
};

// ============================================================================
// Recti
// ============================================================================
struct Recti
{
    int x = 0, y = 0, width = 0, height = 0;

    // ---- Construction ------------------------------------------------------
    static constexpr Recti fromPosSize(Vect2i pos, Vect2i size)   { return {pos.x, pos.y, size.x, size.y}; }
    static constexpr Recti fromCenter(Vect2i center, Vect2i size) { return {center.x - size.x / 2, center.y - size.y / 2, size.x, size.y}; }
    // Spans from the smaller point up to (not including) the larger one.
    static constexpr Recti fromPoints(Vect2i a, Vect2i b)
    {
        Vect2i lo = Vect2i::min(a, b), hi = Vect2i::max(a, b);
        return {lo.x, lo.y, hi.x - lo.x, hi.y - lo.y};
    }

    // ---- Comparison --------------------------------------------------------
    friend constexpr bool operator==(const Recti& a, const Recti& b) { return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height; }
    friend constexpr bool operator!=(const Recti& a, const Recti& b) { return !(a == b); }

    // ---- Edges and points --------------------------------------------------
    constexpr int left() const            { return x; }
    constexpr int right() const           { return x + width; }  // exclusive
    constexpr int top() const             { return y; }
    constexpr int bottom() const          { return y + height; } // exclusive
    constexpr Vect2i position() const     { return {x, y}; }
    constexpr Vect2i size() const         { return {width, height}; }
    constexpr Vect2i center() const       { return {x + width / 2, y + height / 2}; } // rounded down
    constexpr Vect2i topLeft() const      { return {left(), top()}; }
    constexpr Vect2i topRight() const     { return {right(), top()}; }
    constexpr Vect2i bottomLeft() const   { return {left(), bottom()}; }
    constexpr Vect2i bottomRight() const  { return {right(), bottom()}; }
    constexpr int area() const            { return width * height; }
    constexpr bool isEmpty() const        { return width <= 0 || height <= 0; }

    // ---- Tests (half-open: right and bottom edges are outside) -------------
    constexpr bool contains(Vect2i p) const         { return p.x >= x && p.x < right() && p.y >= y && p.y < bottom(); }
    constexpr bool contains(const Recti& r) const   { return r.x >= x && r.right() <= right() && r.y >= y && r.bottom() <= bottom(); }
    constexpr bool intersects(const Recti& r) const { return x < r.right() && right() > r.x && y < r.bottom() && bottom() > r.y; }

    constexpr Recti intersection(const Recti& r) const
    {
        int l = std::max(x, r.x), t = std::max(y, r.y);
        int rr = std::min(right(), r.right()), b = std::min(bottom(), r.bottom());
        if (rr <= l || b <= t) return {};
        return {l, t, rr - l, b - t};
    }

    constexpr Recti united(const Recti& r) const
    {
        int l = std::min(x, r.x), t = std::min(y, r.y);
        return {l, t, std::max(right(), r.right()) - l, std::max(bottom(), r.bottom()) - t};
    }

    // Closest cell inside the rect to p. Rect must not be empty.
    constexpr Vect2i clampPoint(Vect2i p) const { return {std::clamp(p.x, x, right() - 1), std::clamp(p.y, y, bottom() - 1)}; }

    // ---- Transforms --------------------------------------------------------
    constexpr Recti moved(Vect2i offset) const  { return {x + offset.x, y + offset.y, width, height}; }
    constexpr Recti expanded(int amount) const    { return {x - amount, y - amount, width + amount * 2, height + amount * 2}; }
    constexpr Recti expanded(Vect2i amount) const { return {x - amount.x, y - amount.y, width + amount.x * 2, height + amount.y * 2}; }

    // ---- Conversion --------------------------------------------------------
    constexpr Rectf toFloat() const
    {
        return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height)};
    }
    constexpr Rectangle toRectangle() const
    {
        return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height)};
    }
    // Truncates toward zero.
    static constexpr Recti fromRectangle(Rectangle r)
    {
        return {static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.width), static_cast<int>(r.height)};
    }

    friend std::ostream& operator<<(std::ostream& os, const Recti& r)
    {
        return os << '[' << r.x << ',' << r.y << ' ' << r.width << 'x' << r.height << ']';
    }
};

constexpr Recti Rectf::toInt() const
{
    return {static_cast<int>(x), static_cast<int>(y), static_cast<int>(width), static_cast<int>(height)};
}

// ============================================================================
// Circle
// ============================================================================
struct Circle
{
    Vect2f center;
    float radius = 0.0f;

    static constexpr float pi = 3.14159265358979323846f;

    // ---- Comparison --------------------------------------------------------
    friend constexpr bool operator==(const Circle& a, const Circle& b) { return a.center == b.center && a.radius == b.radius; }
    friend constexpr bool operator!=(const Circle& a, const Circle& b) { return !(a == b); }

    // ---- Measurements ------------------------------------------------------
    constexpr float diameter() const      { return radius * 2.0f; }
    constexpr float area() const          { return pi * radius * radius; }
    constexpr float circumference() const { return 2.0f * pi * radius; }
    constexpr Rectf bounds() const        { return {center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f}; }
    // Point on the edge at the given angle.
    Vect2f pointAt(float radians) const   { return center + Vect2f::fromAngle(radians, radius); }

    // ---- Tests -------------------------------------------------------------
    constexpr bool contains(Vect2f p) const { return center.distanceSq(p) <= radius * radius; }
    constexpr bool intersects(const Circle& o) const
    {
        float r = radius + o.radius;
        return center.distanceSq(o.center) <= r * r;
    }
    constexpr bool intersects(const Rectf& r) const { return contains(r.clampPoint(center)); }

    // ---- Transforms --------------------------------------------------------
    constexpr Circle moved(Vect2f offset) const { return {center + offset, radius}; }

    // ---- Conversion (raylib has no circle struct; use with DrawCircleV etc.)
    constexpr Vector2 centerVector2() const { return center.toVector2(); }

    friend std::ostream& operator<<(std::ostream& os, const Circle& c)
    {
        return os << "{center" << c.center << " r=" << c.radius << '}';
    }
};

// ============================================================================
// Hash support: std::unordered_map<Vect2i, T> / std::unordered_set<Vect2i>
// ============================================================================
namespace std
{
template <>
struct hash<Vect2i>
{
    size_t operator()(Vect2i v) const noexcept
    {
        unsigned long long key = (static_cast<unsigned long long>(static_cast<unsigned int>(v.x)) << 32)
                               | static_cast<unsigned int>(v.y);
        return std::hash<unsigned long long>()(key);
    }
};
}