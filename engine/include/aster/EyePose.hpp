#pragma once

#include <cstddef>
#include <cstdint>

namespace aster {

enum class Icon {
    None,
    Spinner,
    Dots,
    Rays,
    Heart,
    Star,
    Drop,
    Question,
    Mic,
    Cloud,
    Alert,
    Speaker,
    Up,
    Battery,
    Bolt,
    Note,
    Check,
    Cross,
    Clock,
    Sun,
    Page,
    Mail,
    Code,
    Focus,
    Blush,
    Tickle, Sleep, Broken, Dizzy, Wave, Server, Alarm
};

enum class Role {
    Idle, Listening, Speaking, Waiting, Locked, Interrupt, Setup,
    Emotion, Neutral, Reaction, Motion, Notification
};

struct Skin {
    float width, height, radius, spacing;
    uint32_t primary, accent, indicator; // 0xRRGGBB
    bool useAccent = false;
    uint8_t pixelSize = 0; // cell size in design units, zero for smooth eyes
};

// Factors are relative to the chosen skin. Radius is a fraction of half the
// shorter side. Negative radius uses the skin default before interpolation.
struct EyePose {
    float width = 1, height = 1, radius = -1, rotation = 0;
    float upper = 0, lower = 0, curvature = 0;
    float scaleX = 1, scaleY = 1, opacity = 1, tint = 0;
    float rise = 0, close = 0, cut = 0;
};

struct Pose {
    EyePose left, right;
    float x = 0, y = 0, spacing = 1;
    uint32_t color = 0;
    float shift = 0;
};

struct Keyframe {
    uint32_t atMs;
    bool smooth;
    Pose pose;
};

struct Track {
    const char* id;
    Role role;
    Icon icon;
    bool repeat;
    uint32_t durationMs;
    const Keyframe* keys;
    size_t count;
    uint32_t color; // 0x1000000 inherits the skin
    bool breathing = false, blink = false;
    uint16_t stepMs = 0; // Optional hold between pose samples, independent of the display FPS.
};

Pose interpolate(const Pose& a, const Pose& b, float weight);
Pose sample(const Track& track, uint64_t elapsedMs, const Skin& skin);
uint32_t blendColor(uint32_t a, uint32_t b, float weight);

} // namespace aster
