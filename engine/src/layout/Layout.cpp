#include <aster/FaceFrame.hpp>
#include <algorithm>
#include <cmath>

namespace aster {
namespace {
float normalized(float value, float minimum = 0) {
    return std::isfinite(value) ? std::clamp(value, minimum, 1.0f) : 0;
}

struct Shape {
    Eye eye;
    float halfX, halfY;
};

Shape shape(const EyePose& p, const Skin& skin, uint32_t color, Controls c) {
    Eye eye{};
    const float voice = normalized(c.voice,-1);
    eye.width = skin.width*p.width*p.scaleX*(1 + voice/42);
    eye.height = skin.height*p.height*p.scaleY*(1 + voice/14);
    eye.open = std::max(.035f,1-std::max(normalized(c.blink),p.close));
    eye.cut = p.cut;
    eye.unit = 1;
    eye.height *= eye.open;
    const float angle = p.rotation * 0.01745329252f;
    eye.sine = std::sin(angle);
    eye.cosine = std::cos(angle);
    eye.radius = std::min(eye.width, eye.height/eye.open)*0.5f*(p.radius < 0 ? skin.radius : p.radius);
    eye.opacity = p.opacity;
    eye.upper = p.upper;
    eye.lower = p.lower;
    eye.curvature = p.curvature;
    eye.color = blendColor(color, skin.accent, p.tint);
    const float a = std::abs(eye.cosine), b = std::abs(eye.sine);
    return {eye, (a*eye.width+b*eye.height)*0.5f, (b*eye.width+a*eye.height)*0.5f};
}

Eye place(Shape shape, float x, float y, float scale, Rect slot) {
    auto& e = shape.eye;
    e.cx = x;
    e.cy = y;
    e.width *= scale;
    e.height *= scale;
    e.radius *= scale;
    e.cut *= scale;
    e.unit = scale;
    const int x0 = std::max(slot.x, int(std::floor(x-shape.halfX*scale)));
    const int y0 = std::max(slot.y, int(std::floor(y-shape.halfY*scale)));
    const int x1 = std::min(slot.x+slot.width, int(std::ceil(x+shape.halfX*scale)));
    const int y1 = std::min(slot.y+slot.height, int(std::ceil(y+shape.halfY*scale)));
    e.bounds = {x0,y0,x1-x0,y1-y0};
    return e;
}
} // namespace

FaceFrame layoutFace(const Pose& p, const Skin& skin, Rect slot, Controls c) {
    const auto left = shape(p.left, skin, p.color, c);
    const auto right = shape(p.right, skin, p.color, c);
    // Both eyes move as a pair. Allow room for rotation before applying gaze.
    const float gap = std::max(skin.spacing*p.spacing, left.halfX+right.halfX+3);
    const float span = gap*0.5f + std::max(left.halfX,right.halfX);
    const float height = std::max(left.halfY,right.halfY);
    const auto fit = fitFace(slot);
    const float scale = std::min({fit.scale, slot.width/(2*span), slot.height/(2*height)});
    const float dx = std::max(0.0f, slot.width*0.5f-span*scale);
    const float dy = std::max(0.0f, slot.height*0.5f-height*scale);
    const float x = fit.center_x + std::clamp(p.shift*scale +
        normalized(p.x+normalized(c.gazeX,-1),-1)*dx, -dx, dx);
    const float y = fit.center_y + normalized(p.y+normalized(c.gazeY,-1),-1)*dy;
    const auto lifted = [&](float offset, const Shape& eye) {
        const float room = std::max(0.f,slot.height*.5f-eye.halfY*scale);
        return fit.center_y + std::clamp(y-fit.center_y+(offset-2*normalized(c.voice,-1))*scale,-room,room);
    };
    FaceFrame result{};
    result.pixelSize = skin.pixelSize;
    result.left = place(left, x-gap*scale*0.5f, lifted(p.left.rise,left), scale, slot);
    result.right = place(right, x+gap*scale*0.5f, lifted(p.right.rise,right), scale, slot);
    return result;
}

} // namespace aster
