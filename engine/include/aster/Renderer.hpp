#pragma once

#include "FaceFrame.hpp"

namespace aster {

enum class EyeBackend { Vector, Sdf };
enum class Mode { Sleep, Idle, Normal, Expressive, Degraded };
struct DisplayCapabilities {
    bool partialRefresh;
    unsigned maxFps, maxBufferBytes, frameBudgetUs;
};

// Synchronous RGB565 writer. The callback must copy the tile before returning.
// Coordinates are display-relative. Optional layers are composed separately by Display.
struct Surface {
    void* context;
    bool (*write)(void*, Rect, const uint16_t*);
    uint16_t* scratch;
    size_t capacityPixels;
    uint16_t background = 0;
};

enum class Result { Presented, Skipped, Invalid, WriteFailed };

class Renderer {
public:
    Renderer(DisplayLayout layout, DisplayCapabilities caps,
             EyeBackend backend = EyeBackend::Vector)
        : layout_(layout), caps_(caps), backend_(backend) {}
    void setBackend(EyeBackend backend) {
        if (backend_ != backend) { backend_ = backend; invalidate(); }
    }
    Result draw(const FaceFrame& frame, Surface target, uint64_t now,
                Mode mode = Mode::Normal);
    void reportCost(unsigned elapsedUs);
    void invalidate() { valid_ = false; }
    unsigned fps(Mode mode) const;
private:
    DisplayLayout layout_;
    DisplayCapabilities caps_;
    EyeBackend backend_;
    FaceFrame previous_{};
    Rect oldEffects_{};
    uint64_t last_ = 0;
    unsigned phase_ = 0, lastRate_ = 0; // thousandths of a frame, frames/s
    uint16_t background_ = 0;
    bool valid_ = false;
    unsigned recovery_ = 0;
};

} // namespace aster
