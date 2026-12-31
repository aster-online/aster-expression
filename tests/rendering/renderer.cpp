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
    unsigned failAt = 0;
    int top = 32, bottom = 198;
    Surface surface() { return {this,write,scratch,200,0}; }
    static bool write(void* ptr,Rect tile,const uint16_t* source) {
        auto& self = *static_cast<PanelBuffer*>(ptr);
        if (self.fail || (self.failAt && self.writes==self.failAt)) return false;
        assert(tile.width>0 && tile.height>0);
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

static void checkSmile(EyeBackend backend) {
    PanelBuffer panel{};
    Renderer renderer(display_k151,caps_k151,backend);
    const auto frame = layoutFace(sample(track_cuddle,620,skin_classic),
                                  skin_classic,display_k151.face,{});
    assert(renderer.draw(frame,panel.surface(),0)==Result::Presented);
    for (const auto& eye : {frame.left,frame.right}) {
        int center=0, bottom=0, tip=0;
        for (int y=eye.bounds.y;y<eye.bounds.y+eye.bounds.height;++y) {
            for (int x=eye.bounds.x;x<eye.bounds.x+eye.bounds.width;++x) {
                if (((panel.pixels[320*y+x]>>5)&63)<32) continue;
                tip=y;
                if (x==int(eye.cx)) { ++center; bottom=y; }
            }
        }
        assert(center>=55 && center<=58);
        assert(tip-bottom>=18 && tip-bottom<=22);
    }
}

int main() {
    checkSmile(EyeBackend::Vector);
    checkSmile(EyeBackend::Sdf);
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
    unsigned recoveries=0;
    for (auto backend : {EyeBackend::Vector,EyeBackend::Sdf}) {
        r.setBackend(backend);
        ref.setBackend(backend);
        legacyRenderer.setBackend(backend);
        Renderer legacyRef(legacy,caps_compact,backend);
        PanelBuffer legacyFull{};
        legacyFull.top=41;
        legacyFull.bottom=197;
        for (const auto& skin : {skin_classic,skin_amber,skin_pixel}) for (auto t : tracks) {
            if (t->role == Role::Setup) continue;
            for (auto ms : {0,173,360,611,890,3780}) {
                auto pose = sample(*t,ms,skin);
                auto frame = layoutFace(pose,skin,display_k151.face,
                                        {ms%2 ? -1.f : 1.f,0,0,.4f});
                frame.icon = t->icon;
                frame.iconColor = 0xffffaa;
                frame.phaseMs = ms;
                if(frame.pixelSize)frame.pixelGap=ms<360 ? 0 : 1;
                assert(r.draw(frame,panel.surface(),time)==Result::Presented);
                assert(ref.draw(frame,full.surface(),time)==Result::Presented);
                assert(legacyRenderer.draw(frame,old.surface(),time)==Result::Presented);
                assert(legacyRef.draw(frame,legacyFull.surface(),time)==Result::Presented);
                assert(old.pixels==legacyFull.pixels);
                assert(panel.pixels == full.pixels);
                assert(std::count_if(panel.pixels.begin(),panel.pixels.end(),
                                     [](auto px){return px!=0;}) > 100);
                if(ms==890) {
                    // Lose the third write, then recover immediately. Poison the
                    // whole legacy window to catch stale tiles and partial clears.
                    legacyRenderer.invalidate();
                    old.failAt=old.writes+2;
                    assert(legacyRenderer.draw(frame,old.surface(),time+1)==Result::WriteFailed);
                    assert(old.writes==old.failAt);
                    old.failAt=0;
                    std::fill_n(old.pixels.begin()+41*320,320*156,0xabcd);
                    assert(legacyRenderer.draw(frame,old.surface(),time+2)==Result::Presented);
                    assert(old.pixels==legacyFull.pixels);
                    frame.hidden=true;
                    assert(legacyRenderer.draw(frame,old.surface(),time+3)==Result::Skipped);
                    frame.hidden=false;
                    std::fill_n(old.pixels.begin()+41*320,320*156,0xabcd);
                    assert(legacyRenderer.draw(frame,old.surface(),time+4)==Result::Presented);
                    assert(old.pixels==legacyFull.pixels);
                    ++recoveries;
                }
                time+=60;
            }
        }
    }
    assert(recoveries==43*3*2);
    assert(old.largest<=153);
    assert(panel.largest<=153 && full.largest<=200);
    assert(panel.scratch[153]==0xabcd);
    std::printf("%u matching RGB565 frames\n",unsigned((time-200)/60));
}
