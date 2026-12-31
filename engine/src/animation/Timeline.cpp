#include <aster/EyePose.hpp>
#include <algorithm>
#include <cmath>

namespace aster {
namespace {
float mix(float a, float b, float w) {
    return a + (b - a) * w;
}

EyePose mixEye(const EyePose& a, const EyePose& b, float w) {
    return {mix(a.width,b.width,w), mix(a.height,b.height,w),
            mix(a.radius,b.radius,w), mix(a.rotation,b.rotation,w),
            mix(a.upper,b.upper,w), mix(a.lower,b.lower,w),
            mix(a.curvature,b.curvature,w), mix(a.scaleX,b.scaleX,w),
            mix(a.scaleY,b.scaleY,w), mix(a.opacity,b.opacity,w),
            mix(a.tint,b.tint,w), mix(a.rise,b.rise,w),
            mix(a.close,b.close,w), mix(a.cut,b.cut,w)};
}
} // namespace

uint32_t blendColor(uint32_t a, uint32_t b, float weight) {
    uint32_t result = 0;
    for (int shift : {0, 8, 16}) {
        float v = mix((a >> shift) & 255, (b >> shift) & 255, weight);
        result |= static_cast<uint32_t>(v + 0.5f) << shift;
    }
    return result;
}

Pose interpolate(const Pose& a, const Pose& b, float w) {
    return {mixEye(a.left,b.left,w), mixEye(a.right,b.right,w),
            mix(a.x,b.x,w), mix(a.y,b.y,w), mix(a.spacing,b.spacing,w),
            blendColor(a.color,b.color,w),mix(a.shift,b.shift,w)};
}

Pose sample(const Track& track, uint64_t elapsed, const Skin& skin) {
    const float bob = track.breathing ? 2*std::sin(float(elapsed%3926991)*.0016f) : 0;
    // Blink and breathing follow wall time even when the pose is held.
    const auto phase = elapsed % 4600;
    const float blink = !track.blink || phase < 3700 || phase >= 3870 ? 0.f :
                        phase < 3736 ? .42f : phase < 3806 ? .79f : phase < 3844 ? .32f : .08f;
    if (track.stepMs) elapsed -= elapsed % track.stepMs;
    const auto resolve = [&](Pose p) {
        for (auto* eye : {&p.left, &p.right}) {
            if (eye->radius < 0) eye->radius = skin.radius;
            eye->rise += bob;
            eye->close = std::max(eye->close,blink);
        }
        p.color = track.color > 0xffffff ? skin.primary : track.color;
        if (skin.useAccent && track.role != Role::Locked && p.color != skin.primary)
            p.color = skin.accent;
        return p;
    };
    const auto end = track.keys[track.count - 1].atMs;
    if (track.repeat) elapsed %= end;
    if (elapsed >= end) return resolve(track.keys[track.count - 1].pose);
    const Keyframe* next = std::upper_bound(
        track.keys, track.keys + track.count, elapsed,
        [](uint64_t time, const Keyframe& f) { return time < f.atMs; });
    const auto& prev = next[-1];
    float t = float(elapsed - prev.atMs) / (next->atMs - prev.atMs);
    if (next->smooth) t = t*t*(3 - 2*t);
    return interpolate(resolve(prev.pose), resolve(next->pose), t);
}

} // namespace aster
