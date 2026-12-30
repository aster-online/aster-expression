#pragma once
#include "Layout.hpp"
#include <cstddef>
#include <cstdint>

namespace aster {
struct Panel {
    int width, height;
    DisplayLayout layout;
    int radius = 0;
    const Rect* cutouts = nullptr;
    size_t count = 0;
};

struct DisplayOptions {
    bool signal = false, battery = false, caption = false;
    bool decorations = true;
    uint32_t borderColor = 0x83efdb;
    int borderWidth = 0, cornerRadius = 0;
    uint8_t pixelSize = 0, pixelGap = 0; // Pixel skins only. Zero size inherits the skin.
};

struct Status {
    int signal = -1;  // 0..4 bars; negative omits unknown values
    int battery = -1; // 0..100 percent
    // A8 glyph coverage, row-major, exactly the size of the caption slot.
    const uint8_t* text = nullptr;
    size_t textBytes = 0;
    uint32_t color = 0xabc9cc;
};

// Stateless final compositing pass. Supply fresh scene pixels, in RGB565.
// Call once per host tile, including cleared regions after a style change.
class Display {
public:
    Display(Panel panel, DisplayOptions options);
    bool visible(int x, int y) const;
    bool compose(Rect tile, uint16_t* pixels, size_t capacity, Status status,
                 uint8_t* alpha = nullptr) const;
private:
    bool inside(int x, int y, int inset) const;
    Panel panel_;
    DisplayOptions style_;
    int radius_;
};
} // namespace aster
