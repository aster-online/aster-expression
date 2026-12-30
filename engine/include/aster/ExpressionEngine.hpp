#pragma once

#include "FaceFrame.hpp"
#include "Display.hpp"

namespace aster {

// The host owns the monotonic clock, turn epochs and the ordering of events.
// Tracks and keyframes must outlive this instance (compiled assets are static).
struct Event {
    const Track& track;
    uint64_t epoch;
    uint64_t sequence;
    uint64_t issuedMs;
    float strength = 1;
    uint32_t ttlMs = 0; // optional shorter timeout for overlays
};

class ExpressionEngine {
public:
    ExpressionEngine(Skin skin, DisplayLayout layout, const Track& idle,
                     const Track& listening);
    bool submit(Event event, uint64_t now);
    bool cancel(uint64_t epoch, uint64_t sequence, uint64_t now);
    FaceFrame frame(uint64_t now, Controls controls = {}, DisplayOptions style = {});
    const char* activeId(uint64_t now);
    const DisplayLayout& layout() const { return layout_; }

private:
    struct Layer {
        const Track* track = nullptr;
        uint64_t start = 0;
        uint32_t ttl = 0;
        float strength = 1;
    };
    void advance(uint64_t now);
    Pose mixed(uint64_t now) const;
    void transition(uint64_t now, bool snap);
    Skin skin_;
    DisplayLayout layout_;
    const Track& listening_;
    Layer base_, overlay_;
    Pose from_{};
    uint64_t epoch_ = 0, sequence_ = 0, clock_ = 0;
    uint64_t transitionAt_ = 0;
    uint32_t revision_ = 0;
    bool transitioning_ = false, received_ = false;
};

} // namespace aster
