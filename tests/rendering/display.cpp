#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <algorithm>
#include <cassert>
#include <vector>

using namespace aster;
using namespace aster::assets;

int main() {
    const auto panel = *findDisplay("k151");
    ExpressionEngine engine(skin_classic,panel.layout,track_idle,track_listening);
    assert(engine.submit({track_connecting,1,1,0},0));
    DisplayOptions options;
    assert(engine.frame(300,{},options).icon != Icon::None);
    options.decorations = false;
    assert(engine.frame(300,{},options).icon == Icon::None);
    assert(engine.frame(300).icon != Icon::None);

    const auto label = panel.layout.caption;
    std::vector<uint8_t> text(label.width*label.height,255);
    Status data{4,86,text.data(),text.size()};
    auto draw = [&](DisplayOptions o, Status s) {
        std::vector<uint16_t> pixels(panel.width*panel.height);
        Display surface(panel,o);
        assert(surface.compose({0,0,panel.width,panel.height},pixels.data(),pixels.size(),s));
        return pixels;
    };
    auto blank = draw({},data);
    assert(std::all_of(blank.begin(),blank.end(),[](auto x){return !x;}));
    options.battery = true;
    const auto battery = draw(options,data);
    assert(battery!=blank && draw(options,{})==blank);
    options.battery = false;
    options.signal = true;
    const auto signal = draw(options,data);
    assert(signal!=blank && signal!=battery);
    for (size_t i=0; i<signal.size(); ++i) assert(!signal[i] || !battery[i]);
    options.signal = false;
    options.caption = true;
    auto caption = draw(options,data);
    assert(caption[label.y*panel.width+label.x]!=0);
    assert(size_t(std::count(caption.begin(),caption.end(),uint16_t(0)))==caption.size()-text.size());
    assert(draw(options,{4,86,text.data(),text.size()-1})==blank);
    options.battery = options.signal = true;
    options.borderWidth = 3;
    options.borderColor = 0xff0000;
    options.cornerRadius = 18;
    for (auto id : {"k151","round","cutout","portrait","square","atom","cardputer","stick","watcher","passport"}) {
        const auto& p = *findDisplay(id);
        Display surface(p,options);
        const int w=p.width, h=p.height;
        std::vector<uint16_t> full(w*h,17), tiled(full);
        std::vector<uint8_t> alpha(w*h);
        Rect all{0,0,w,h};
        assert(!surface.compose(all,nullptr,full.size(),data));
        assert(!surface.compose(all,full.data(),full.size()-1,data));
        assert(!surface.compose({1,0,w,h},full.data(),full.size(),data));
        assert(surface.compose(all,full.data(),full.size(),data,alpha.data()));
        assert(!alpha[0] && !full[0] && alpha[w*h/2+w/2]==255);
        assert(full[(h-1)*w+w/2]==0xf800 && full[(h-4)*w+w/2]==17);
        if (p.count) {
            auto hole=p.cutouts[0];
            assert(!alpha[hole.y*w+hole.x] && full[hole.y*w+hole.x-1]==0xf800);
        }
        for (int y=0;y<h;y+=7) {
            auto rows=std::min(7,h-y);
            assert(surface.compose({0,y,w,rows},tiled.data()+y*w,w*rows,data));
        }
        assert(tiled==full);
    }
}
