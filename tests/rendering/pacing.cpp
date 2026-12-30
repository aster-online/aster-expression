#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <cassert>
#include <cstdio>
using namespace aster;
using namespace aster::assets;

int main() {
    ExpressionEngine engine(skin_classic,display_k151,track_idle,track_listening);
    auto f=engine.frame(0);
    uint16_t scratch[160];
    Surface surface{nullptr,[](void*, Rect, const uint16_t*){return true;},scratch,160};
    for (auto mode : {Mode::Expressive,Mode::Normal,Mode::Idle,Mode::Sleep,Mode::Degraded}) {
        Renderer renderer(display_k151,caps_k151);
        const auto rate=renderer.fps(mode);
        unsigned count=0;
        // Start above UINT32_MAX. Every 16 ms tick must follow the wall clock.
        constexpr uint64_t epoch=0x100000000ULL;
        for (unsigned ms=0;ms<10000;ms+=16) {
            auto result=renderer.draw(f,surface,epoch+ms,mode);
            if (result==Result::Presented) ++count;
            assert(count==1+ms*rate/1000);
        }
        assert(count==10*rate);
        std::printf("%u fps: %u presentations over 625 ticks\n",rate,count);
    }
    Renderer r(display_k151,caps_k151);
    auto tick=[&](uint64_t now){return r.draw(f,surface,now,Mode::Expressive);};
    assert(tick(0)==Result::Presented);
    assert(tick(16)==Result::Skipped);
    assert(tick(32)==Result::Presented);
    assert(tick(31)==Result::Skipped);
    r.reportCost(5001);
    assert(tick(48)==Result::Skipped);
    assert(tick(115)==Result::Skipped);
    assert(tick(116)==Result::Presented);
    for(int i=0;i<8;i++)r.reportCost(10);
    assert(tick(133)==Result::Presented);
    assert(tick(99999)==Result::Presented);
    assert(tick(100000)==Result::Skipped);
    ++f.revision;
    assert(tick(100000)==Result::Presented);
    assert(tick(100016)==Result::Skipped);
    r.invalidate();
    assert(tick(100016)==Result::Presented);
    assert(tick(UINT64_MAX-1)==Result::Presented);
    assert(tick(UINT64_MAX)==Result::Skipped);
}
