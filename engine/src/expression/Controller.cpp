#include <aster/ExpressionEngine.hpp>
#include <algorithm>
#include <cmath>

namespace aster {
namespace {
constexpr uint32_t fadeMs = 104;

bool dialogue(Role role) {
    return role == Role::Listening || role == Role::Speaking;
}
int priority(Role role) {
    switch (role) {
    case Role::Neutral:
    case Role::Emotion: return 1;
    case Role::Notification: return 2;
    case Role::Reaction: return 3;
    case Role::Motion: return 4;
    default: return 0;
    }
}
bool protectedState(Role role) {
    return role == Role::Setup || role == Role::Locked ||
           role == Role::Interrupt || role == Role::Waiting;
}
} // namespace

ExpressionEngine::ExpressionEngine(Skin skin, DisplayLayout layout,
                                   const Track& idle, const Track& listening)
    : skin_(skin), layout_(layout), listening_(listening), base_{&idle} {}

Pose ExpressionEngine::mixed(uint64_t now) const {
    Pose pose = sample(*base_.track, now - base_.start, skin_);
    if (overlay_.track) {
        const Pose top = sample(*overlay_.track, now - overlay_.start, skin_);
        pose = interpolate(pose, top, overlay_.strength);
    }
    if (transitioning_ && now - transitionAt_ < fadeMs) {
        const auto age = now - transitionAt_;
        const bool onset = overlay_.track != nullptr;
        // Enter promptly and take one extra beat to release.
        const float weight = onset ? (age < 16 ? 0.f : age < 58 ? .81f : 1.f)
                                   : (age < 27 ? 0.f : age < 65 ? .26f : .84f);
        pose = interpolate(from_, pose, weight);
    }
    return pose;
}

void ExpressionEngine::transition(uint64_t now, bool snap) {
    if (!snap) from_ = mixed(now);
    transitioning_ = !snap;
    transitionAt_ = now;
}

void ExpressionEngine::advance(uint64_t now) {
    clock_ = std::max(clock_, now);
    if (base_.track->role == Role::Interrupt &&
        clock_ - base_.start >= base_.track->durationMs) {
        base_ = {&listening_, base_.start + base_.track->durationMs};
        transitioning_ = false;
        ++revision_;
    }
    if (overlay_.track && overlay_.ttl && clock_ - overlay_.start >= overlay_.ttl) {
        // Set the fade's origin to actual expiry, even across a long skipped frame.
        transition(overlay_.start + overlay_.ttl, false);
        overlay_ = {};
    }
}

bool ExpressionEngine::cancel(uint64_t epoch, uint64_t sequence, uint64_t now) {
    if (now < clock_ || epoch != epoch_ || (received_ && sequence <= sequence_)) return false;
    advance(now);
    sequence_ = sequence;
    received_ = true;
    if (overlay_.track) {
        transition(now, false);
        overlay_ = {};
        ++revision_;
    }
    return true;
}

bool ExpressionEngine::submit(Event e, uint64_t now) {
    if (now < clock_ || e.issuedMs > now || e.epoch < epoch_ ||
        (received_ && e.epoch == epoch_ && e.sequence <= sequence_) ||
        !std::isfinite(e.strength) || e.strength <= 0 || e.strength > 1) return false;
    advance(now);
    const auto role = e.track.role;
    const auto current = base_.track->role;
    const bool changed = e.epoch != epoch_;
    const bool overlay = priority(role) != 0;
    if (overlay && changed) return false; // only a local state can open an epoch
    // Even a suppressed cue must not replay when the blocking state ends.
    received_ = true;
    sequence_ = e.sequence;
    if (!overlay) {
        if (!changed && base_.track == &e.track) return true;
        // A turn change or interrupt drops the old pose, including a partial fade.
        auto immediate = [](Role r) {
            return r == Role::Interrupt || r == Role::Setup || r == Role::Locked;
        };
        const bool snap = changed || immediate(role) || immediate(current);
        if (snap || protectedState(role) || protectedState(current)) ++revision_;
        transition(now, snap);
        if (changed || !dialogue(role) || !dialogue(current)) overlay_ = {};
        base_ = {&e.track, now};
        epoch_ = e.epoch;
        return true;
    }

    if (protectedState(current) || (e.ttlMs && now - e.issuedMs >= e.ttlMs))
        return false;
    if (role == Role::Neutral) {
        if (overlay_.track && overlay_.track->role == Role::Emotion) {
            transition(now, false);
            overlay_ = {};
        }
        return true;
    }
    if (role == Role::Emotion && !dialogue(current)) return false;
    if (role == Role::Notification && current != Role::Idle) return false;
    if (overlay_.track && priority(role) < priority(overlay_.track->role)) return false;
    uint32_t ttl = e.track.durationMs;
    if (e.ttlMs && (!ttl || e.ttlMs < ttl)) ttl = e.ttlMs;
    if (ttl && now - e.issuedMs >= ttl) return false;
    transition(now, false);
    overlay_ = {&e.track, e.issuedMs, ttl, e.strength};
    return true;
}

const char* ExpressionEngine::activeId(uint64_t now) {
    advance(now);
    return (overlay_.track ? overlay_ : base_).track->id;
}

FaceFrame ExpressionEngine::frame(uint64_t now, Controls inputs, DisplayOptions style) {
    advance(now);
    const auto role = base_.track->role;
    if (role == Role::Setup) {
        FaceFrame hidden;
        hidden.hidden = true;
        return hidden;
    }
    if (role != Role::Speaking) inputs.voice = 0;
    if (protectedState(role)) inputs = {};
    FaceFrame result = layoutFace(mixed(clock_), skin_, layout_.face, inputs);
    if (result.pixelSize) {
        if (style.pixelSize) result.pixelSize = std::clamp<int>(style.pixelSize,6,12);
        result.pixelGap = std::min<int>(style.pixelGap,2);
    }
    const auto& active = overlay_.track ? overlay_ : base_;
    result.revision = revision_;
    result.icon = style.decorations ? active.track->icon : Icon::None;
    result.phaseMs = uint32_t(clock_ - active.start);
    if (result.icon == Icon::Heart && result.phaseMs < 125) result.icon = Icon::None;
    result.iconColor = skin_.indicator;
    return result;
}

} // namespace aster
