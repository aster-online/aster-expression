#pragma once
#include <aster/Renderer.hpp>
#include <algorithm>
#include <cmath>

namespace aster::vector {

inline uint16_t pixel(uint32_t rgb) {
    return uint16_t(((rgb>>8)&0xf800) | ((rgb>>5)&0x07e0) | ((rgb>>3)&31));
}

inline uint16_t blend(uint16_t dst, uint16_t src, float alpha) {
    if (alpha >= 1) return src;
    if (alpha <= 0) return dst;
    const unsigned a = unsigned(alpha*256+0.5f);
    const auto channel=[&](unsigned shift,unsigned mask) {
        const unsigned x=(dst>>shift)&mask, y=(src>>shift)&mask;
        return ((x*(256-a)+y*a+128)>>8)<<shift;
    };
    return uint16_t(channel(11,31)|channel(5,63)|channel(0,31));
}

struct Point { float x, y; };
struct Contour {
    Point points[72];
    int count = 0;
    void line(Point p) { points[count++] = p; }
    void curve(Point p, Point q, Point end, int steps = 10);
    void paint(Rect tile, uint16_t* buffer, Rect bounds, uint16_t color, float alpha) const;
};
void eyePath(Contour& path, const Eye& eye, bool left);

// An empty path selects the analytic rounded rectangle distance.
bool analyticEye(const Eye& eye);
void paintSdf(const Eye& eye, const Contour& path, Rect tile, uint16_t* pixels);

struct Stroke {
    Point a,b;
    float radius, opacity;
    uint16_t color;
};

struct Effects {
    Contour fill;
    uint16_t fillColor = 0;
    Stroke strokes[40];
    int count = 0;
    Rect bounds{};
    void build(const FaceFrame& frame, DisplayLayout layout, uint16_t background);
    void paint(Rect tile, uint16_t* buffer) const;
};
} // namespace aster::vector
