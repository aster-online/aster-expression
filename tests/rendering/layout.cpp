#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/generated/Catalog.hpp>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace aster;
using namespace aster::assets;

constexpr auto k151 = fitFace(display_k151.face);
static_assert(k151.x(-65) == 95 && k151.x(65) == 225 && k151.y(0) == 119);
static_assert(display_k151.indicator.y >= 41 && display_k151.indicator.y +
              display_k151.indicator.height <= 41+156);
constexpr auto wide = fitFace({0,0,320,71});
static_assert(wide.scale == 0.5f && wide.center_x == 160);

void verify(Eye eye, Rect slot) {
    const float dx = (std::abs(eye.cosine)*eye.width+std::abs(eye.sine)*eye.height)/2;
    const float dy = (std::abs(eye.sine)*eye.width+std::abs(eye.cosine)*eye.height)/2;
    // Verify the geometric extents independently of the final pixel clip.
    assert(eye.cx-dx >= slot.x-.001f && eye.cx+dx <= slot.x+slot.width+.001f);
    assert(eye.cy-dy >= slot.y-.001f && eye.cy+dy <= slot.y+slot.height+.001f);
    const auto b = eye.bounds;
    assert(b.width > 0 && b.height > 0 && b.x >= slot.x && b.y >= slot.y);
    assert(b.x+b.width <= slot.x+slot.width && b.y+b.height <= slot.y+slot.height);
}

int main() {
    auto pose = sample(track_neutral,0,skin_classic);
    for (int sign : {-1,1}) {
        auto f = layoutFace(pose,skin_classic,display_k151.face,{float(sign)});
        assert(f.left.cx == 95+sign*25 && f.right.cx == 225+sign*25);
    }
    unsigned samples = 0;
    for (auto panel : {display_k151,display_round,display_square,display_cutout,display_portrait,
                       display_atom,display_cardputer,display_stick,display_watcher,display_passport}) {
        for (auto skin : {skin_classic,skin_amber,skin_pixel}) {
            for (auto track : tracks) {
                auto end = track->keys[track->count-1].atMs;
                for (uint32_t ms=0; ms<end+16; ms+=16) {
                    auto p = sample(*track,ms,skin);
                    for (float x : {-1.f,0.f,1.f}) for (float y : {-1.f,1.f}) {
                        auto f = layoutFace(p,skin,panel.face,{x,y,x==0 ? 1.f : 0.f,1});
                        verify(f.left,panel.face);
                        verify(f.right,panel.face);
                        assert(f.left.bounds.x+f.left.bounds.width <= f.right.bounds.x);
                        ++samples;
                    }
                }
            }
            pose.left.rotation = 35;
            pose.left.width = 1.3f;
            pose.left.height = 1.35f;
            pose.left.scaleX = pose.left.scaleY = 1.3f;
            auto extreme = layoutFace(pose,skin,panel.face,{1,-1,0,1});
            verify(extreme.left,panel.face);
            verify(extreme.right,panel.face);
        }
    }
    std::printf("%u geometry samples\n",samples);
}
