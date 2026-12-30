#pragma once

namespace aster {

// Post-rotation logical pixels. Layouts are validated offline before use.
struct Rect {
    int x, y, width, height;
};

struct DisplayLayout {
    Rect face, indicator, status, caption;
    Rect artwork{}; // Optional validated overlay area for original-size effects
};

struct FaceTransform {
    float center_x, center_y, scale;

    constexpr float x(float offset) const { return center_x + offset * scale; }
    constexpr float y(float offset) const { return center_y + offset * scale; }
};

// Offsets are relative to the eye-pair center in the 248 x 142 design box.
constexpr FaceTransform fitFace(Rect slot) {
    const float sx = slot.width / 248.0f;
    const float sy = slot.height / 142.0f;
    return {slot.x + slot.width * 0.5f, slot.y + slot.height * 0.5f, sx < sy ? sx : sy};
}

}  // namespace aster
