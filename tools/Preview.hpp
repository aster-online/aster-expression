#pragma once
// Shared host-only replay for native tests and the browser. No device I/O.
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <algorithm>
#include <cmath>

namespace aster::preview {
using namespace assets;

struct Image {
    int width;
    uint16_t* pixels;
    static bool write(void* ctx, Rect r, const uint16_t* p) {
        auto& image = *static_cast<Image*>(ctx);
        for (int y=0; y<r.height; ++y)
            std::copy_n(p+y*r.width, r.width,
                        image.pixels+(r.y+y)*image.width+r.x);
        return true;
    }
};

// Replay the same ordered local events at any seek position. No microphone,
// network or simulated upstream work is needed to exercise interruption.
inline void dialogue(ExpressionEngine& engine, uint64_t now) {
    const Event events[] = {
        {track_connecting, 1, 1, 0},
        {track_listening, 1, 2, 1600},
        {track_thinking, 1, 3, 2600},
        {track_speaking, 1, 4, 4000},
        {track_surprised, 1, 5, 4200},
        {track_happy, 1, 6, 5300},
        {track_interrupt, 2, 1, 6200},
    };
    for (auto e : events) if (e.issuedMs <= now) engine.submit(e,e.issuedMs);
}

inline int render(const Panel* panel, const Skin* skin, const Track* track,
                  uint64_t now, uint16_t* pixels, DisplayOptions style = {},
                  EyeBackend backend = EyeBackend::Vector) {
    const bool demo = !track;
    ExpressionEngine engine(*skin,panel->layout,track_idle,track_listening);
    Controls inputs{};
    if (demo) {
        dialogue(engine,now);
        inputs.voice = 0.5f + 0.5f*std::sin(0.023f*now);
    } else {
        const auto& start = track->role == Role::Emotion || track->role == Role::Neutral
            ? track_listening : track_idle;
        engine.submit({start,1,1,0},0);
        if (track->role == Role::Speaking) {
            // The demo pauses between phrases. Device playback supplies its own energy.
            const float t = float(now % 2740);
            const auto word = [t](float at, float width) {
                const float x = (t-at)/width;
                return std::exp(-x*x);
            };
            inputs.voice = .54f*word(292,112) + .32f*word(576,90) + .63f*word(968,137)
                         + .42f*word(1688,108) + .56f*word(2014,138);
        }
        if (!engine.submit({*track,1,2,0,1,60000},0)) return 3;
    }
    Image image{panel->width, pixels};
    std::fill_n(pixels,panel->width*panel->height,0);
    uint16_t scratch[3200];
    Renderer renderer(panel->layout,caps_k151,backend);
    auto frame = engine.frame(now,inputs,style);
    if (!frame.hidden &&
        renderer.draw(frame,{&image,Image::write,scratch,3200,0},now)
            != Result::Presented) return 4;
    return frame.hidden ? 1 : 0;
}

} // namespace aster::preview
