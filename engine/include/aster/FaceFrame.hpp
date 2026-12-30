#pragma once

#include "EyePose.hpp"
#include "Layout.hpp"

namespace aster {

struct Eye {
    Rect bounds{};
    float cx, cy, width, height, radius;
    float sine, cosine;
    float upper, lower, curvature, opacity;
    uint32_t color;
    float cut, open, unit;
};

struct FaceFrame {
    Eye left{}, right{};
    Icon icon = Icon::None;
    uint32_t iconColor = 0;
    uint32_t phaseMs = 0;
    uint32_t revision = 0; // urgent state changes bypass frame pacing
    bool hidden = false;
    uint8_t pixelSize = 0, pixelGap = 0;
};

struct Controls {
    float gazeX = 0, gazeY = 0; // normalized offsets
    float blink = 0;           // 0..1
    float voice = 0;           // positive playback level; signed excursions for scripted replay
};

FaceFrame layoutFace(const Pose& pose, const Skin& skin, Rect slot, Controls controls);

} // namespace aster
