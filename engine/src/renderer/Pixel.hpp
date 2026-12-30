#pragma once
#include <aster/Renderer.hpp>

namespace aster::pixel {

// Small, opaque masks. A scanline is one word, independent of panel resolution.
struct Bitmap {
    Rect bounds{};
    int step = 1;
    uint16_t color = 0;
    uint32_t rows[32]{};
    void build(const Eye&, bool left, Rect face, int cell);
    void paint(Rect tile, uint16_t* pixels, int gap) const;
};

struct Sprite {
    Rect bounds;
    int step;
    uint16_t color;
    const char* cells;
    void paint(Rect tile, uint16_t* pixels, int gap) const;
};

struct Scene {
    Bitmap left,right;
    Sprite sprites[6];
    int count = 0, gap = 0;
    Rect bounds{}; // combined decoration damage
    void build(const FaceFrame&, DisplayLayout);
    void paint(Rect tile, uint16_t* pixels) const;
};
} // namespace aster::pixel
