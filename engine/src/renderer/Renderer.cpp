#include "Vector.hpp"
#include "Pixel.hpp"
#include <algorithm>
#include <cmath>

namespace aster {
namespace {
bool unchanged(const Eye& a, const Eye& b) {
    return a.cx == b.cx && a.cy == b.cy && a.width == b.width && a.height == b.height &&
           a.radius == b.radius && a.sine == b.sine && a.cosine == b.cosine &&
           a.upper == b.upper && a.lower == b.lower && a.curvature == b.curvature &&
           a.opacity == b.opacity && a.color == b.color && a.cut == b.cut && a.open == b.open;
}

Rect united(Rect a, Rect b) {
    const int x = std::min(a.x,b.x), y = std::min(a.y,b.y);
    return {x,y,std::max(a.x+a.width,b.x+b.width)-x,
                std::max(a.y+a.height,b.y+b.height)-y};
}
bool inside(Rect box, Rect region) {
    return box.x >= region.x && box.y >= region.y && box.width > 0 && box.height > 0 &&
           box.width <= region.width && box.height <= region.height &&
           box.x <= region.x+region.width-box.width &&
           box.y <= region.y+region.height-box.height;
}
} // namespace

unsigned Renderer::fps(Mode mode) const {
    unsigned limit = 30;
    switch (mode) {
    case Mode::Sleep: limit = 3; break;
    case Mode::Idle: limit = 15; break;
    case Mode::Expressive: limit = 60; break;
    case Mode::Degraded: limit = 12; break;
    case Mode::Normal: break;
    }
    if (recovery_) limit = std::min(limit,12u);
    return std::min(limit,caps_.maxFps);
}

void Renderer::reportCost(unsigned elapsedUs) {
    if (elapsedUs > caps_.frameBudgetUs) recovery_ = 8;
    else if (recovery_) --recovery_;
}

Result Renderer::draw(const FaceFrame& frame, Surface target, uint64_t now, Mode mode) {
    if (frame.hidden) {
        invalidate(); // The host now owns the entire page.
        return Result::Skipped;
    }
    const size_t capacity = std::min<size_t>(target.capacityPixels,caps_.maxBufferBytes/2);
    const auto rate = fps(mode);
    if (!target.scratch || !target.write || !capacity || !rate ||
        !inside(frame.left.bounds,layout_.face) || !inside(frame.right.bounds,layout_.face))
        return Result::Invalid;
    // Accumulate fractional deadlines instead of restarting a rounded-up
    // interval at each host tick. Present at most one frame after a stall.
    unsigned phase = 0;
    if (valid_ && now < last_) return Result::Skipped;
    if (valid_ && previous_.revision == frame.revision && previous_.icon == frame.icon &&
        previous_.pixelSize == frame.pixelSize && previous_.pixelGap == frame.pixelGap) {
        const unsigned elapsed = unsigned(std::min<uint64_t>(now-last_,1000));
        const unsigned progress = elapsed*rate + (rate == lastRate_ ? phase_ : 0);
        if (progress < 1000) return Result::Skipped;
        if (progress < 2000) phase = progress-1000;
    }

    Rect leftBox=frame.left.bounds,rightBox=frame.right.bounds,effectsBox{};
    const auto present = [&](auto paint) {
        const auto flush = [&](Rect box) {
            if (box.width<=0 || box.height<=0) return true;
            const int width = std::min<size_t>(capacity,box.width);
            const int height = std::min<size_t>(capacity/width,box.height);
            for (int y=box.y; y<box.y+box.height; y+=height) {
                for (int x=box.x; x<box.x+box.width; x+=width) {
                    Rect tile{x,y,std::min(width,box.x+box.width-x),
                                  std::min(height,box.y+box.height-y)};
                    std::fill_n(target.scratch,tile.width*tile.height,target.background);
                    paint(tile,target.scratch);
                    if (!target.write(target.context,tile,target.scratch)) return false;
                }
            }
            return true;
        };
        const bool full = !valid_ || !caps_.partialRefresh || background_ != target.background ||
                          previous_.pixelSize != frame.pixelSize || previous_.pixelGap != frame.pixelGap;
        // Every damaged tile gets both eye paths and current effects. Old
        // decoration extents may be nowhere near the new indicator position.
        return full ?
            (layout_.artwork.width ? flush(layout_.artwork) :
                                    flush(layout_.face) && flush(layout_.indicator)) :
            ((unchanged(previous_.left,frame.left) ||
              flush(united(previous_.left.bounds,leftBox))) &&
             (unchanged(previous_.right,frame.right) ||
              flush(united(previous_.right.bounds,rightBox))) &&
             flush(oldEffects_) && flush(effectsBox));
    };
    bool ok;
    if (frame.pixelSize) {
        pixel::Scene scene;
        scene.build(frame,layout_);
        leftBox=scene.left.bounds;
        rightBox=scene.right.bounds;
        effectsBox=scene.bounds;
        ok=present([&](Rect tile,uint16_t* pixels){scene.paint(tile,pixels);});
    } else {
        vector::Contour left,right;
        const bool sdf = backend_ == EyeBackend::Sdf;
        if (!sdf || !vector::analyticEye(frame.left)) vector::eyePath(left,frame.left,true);
        if (!sdf || !vector::analyticEye(frame.right)) vector::eyePath(right,frame.right,false);
        vector::Effects effects;
        effects.build(frame,layout_,target.background);
        effectsBox=effects.bounds;
        ok=present([&](Rect tile,uint16_t* pixels) {
            if (sdf) {
                vector::paintSdf(frame.left,left,tile,pixels);
                vector::paintSdf(frame.right,right,tile,pixels);
            } else {
                left.paint(tile,pixels,frame.left.bounds,
                           vector::pixel(frame.left.color),frame.left.opacity);
                right.paint(tile,pixels,frame.right.bounds,
                            vector::pixel(frame.right.color),frame.right.opacity);
            }
            effects.paint(tile,pixels);
        });
    }
    if (!ok) {
        invalidate(); // A partial write requires full recovery.
        return Result::WriteFailed;
    }
    background_ = target.background;
    oldEffects_ = effectsBox;
    phase_ = phase;
    lastRate_ = rate;
    last_ = now;
    previous_ = frame;
    previous_.left.bounds = leftBox;
    previous_.right.bounds = rightBox;
    valid_ = true;
    return Result::Presented;
}
} // namespace aster
