#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>

using namespace aster;
using namespace aster::assets;

struct PanelBuffer {
    std::array<uint16_t,320*240> pixels{};
    uint16_t scratch[201]{};
    unsigned largest = 0, writes = 0;
    bool fail = false;
    int top = 32, bottom = 198;
    Surface surface() { return {this,write,scratch,200,0}; }
    static bool write(void* ptr,Rect tile,const uint16_t* source) {
        auto& self = *static_cast<PanelBuffer*>(ptr);
        if (self.fail) return false;
        assert(tile.x >= 0 && tile.y >= self.top && tile.x+tile.width <= 320 &&
               tile.y+tile.height <= self.bottom);
        ++self.writes;
        self.largest = std::max(self.largest,unsigned(tile.width*tile.height));
        for (int j=0;j<tile.height;++j)
            std::copy_n(source+j*tile.width,tile.width,
                        self.pixels.data()+(tile.y+j)*320+tile.x);
        return true;
    }
};

int main() {
    auto limited = caps_k151;
    limited.maxBufferBytes = 306;
    Renderer r(display_k151,limited);
    Renderer ref(display_k151,caps_compact);
    PanelBuffer panel{}, full{};
    panel.scratch[153] = 0xabcd;
    ExpressionEngine engine(skin_classic,display_k151,track_idle,track_listening);
    assert(r.fps(Mode::Sleep)==3 && r.fps(Mode::Idle)==15);
    assert(r.fps(Mode::Normal)==30 && r.fps(Mode::Expressive)==60);
    assert(ref.fps(Mode::Expressive)==20);
    r.reportCost(5001);
    assert(r.fps(Mode::Normal)==12);
    for (int i=0;i<8;++i) r.reportCost(2000);
    assert(r.fps(Mode::Normal)==30);
    assert(engine.submit({track_connecting,1,1,0},0));
    auto f = engine.frame(0);
    assert(r.draw(f,{},0)==Result::Invalid);
    assert(r.draw(f,panel.surface(),0)==Result::Presented);
    auto at = [&](int x,int y) { return panel.pixels[y*320+x]; };
    // At t=0 the brightest spoke is at three o'clock.
    assert(at(288,51)==0 && at(300,51)>at(276,51) && at(276,51)!=0);
    auto legacy=display_k151;
    legacy.artwork={0,41,320,156};
    PanelBuffer old;
    old.top=41; old.bottom=197;
    Renderer legacyRenderer(legacy,limited);
    assert(legacyRenderer.draw(f,old.surface(),0)==Result::Presented);
    assert(r.draw(f,panel.surface(),1)==Result::Skipped);
    assert(engine.submit({track_interrupt,2,1,2},2));
    f=engine.frame(2);
    assert(r.draw(f,panel.surface(),2)==Result::Presented);
    assert(ref.draw(f,full.surface(),2)==Result::Presented);
    assert(panel.pixels==full.pixels);
    const auto writes = panel.writes;
    assert(r.draw(f,panel.surface(),40)==Result::Presented);
    assert(panel.writes == writes);
    auto changed = panel.surface();
    changed.background = 0x1234;
    assert(r.draw(f,changed,80)==Result::Presented);
    assert(panel.pixels[50*320+65]==0x1234);
    panel.fail=true;
    assert(r.draw(f,panel.surface(),120)==Result::WriteFailed);
    panel.fail=false;
    assert(r.draw(f,panel.surface(),121)==Result::Presented);
    f.hidden=true;
    assert(r.draw(f,panel.surface(),122)==Result::Skipped);
    panel.pixels[50*320+65]=0xffff;
    f.hidden=false;
    assert(r.draw(f,panel.surface(),123)==Result::Presented);
    assert(panel.pixels==full.pixels);
    uint64_t time = 200;
    for (auto t : tracks) {
        if (t->role == Role::Setup) continue;
        for (auto ms : {0,173,360,611,890}) {
            auto pose = sample(*t,ms,skin_classic);
            auto frame = layoutFace(pose,skin_classic,display_k151.face,
                                    {ms%2 ? -1.f : 1.f,0,0,.4f});
            frame.icon = t->icon;
            frame.iconColor = 0xffffaa;
            frame.phaseMs = ms;
            assert(r.draw(frame,panel.surface(),time)==Result::Presented);
            assert(ref.draw(frame,full.surface(),time)==Result::Presented);
            assert(legacyRenderer.draw(frame,old.surface(),time)==Result::Presented);
            assert(panel.pixels == full.pixels);
            assert(std::count_if(panel.pixels.begin(),panel.pixels.end(),
                                 [](auto px){return px!=0;}) > 100);
            time+=60;
        }
    }
    assert(panel.largest<=153 && full.largest<=200);
    assert(panel.scratch[153]==0xabcd);
    std::printf("%u matching RGB565 frames\n",unsigned((time-200)/60));
}
