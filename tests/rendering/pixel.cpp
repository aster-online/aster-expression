#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/generated/Catalog.hpp>
#include "../../engine/src/renderer/Pixel.hpp"
#include <aster/ExpressionEngine.hpp>
#include <cassert>
#include <cstdio>
#include <string>

using namespace aster;
using namespace aster::assets;

static void verify(const pixel::Bitmap& eye) {
    const auto box=eye.bounds;
    const int w=box.width/eye.step,h=box.height/eye.step;
    assert(w>=1 && h>=1 && w<=32 && h<=32);
    assert(w*eye.step==box.width && h*eye.step==box.height);
    uint32_t seen[32]{};
    int first=-1;
    for(int j=0;j<h;++j) if(eye.rows[j]) {first=j;break;}
    assert(first>=0);
    seen[first]=eye.rows[first] & -eye.rows[first];
    // Every cell must connect to the rest through a shared edge, even in a wink.
    bool changed;
    do {
        changed=false;
        for(int j=0;j<h;++j) {
            const auto old=seen[j];
            const auto neighbors=(old<<1)|(old>>1)|(j?seen[j-1]:0)|(j+1<h?seen[j+1]:0);
            seen[j]|=neighbors&eye.rows[j];
            changed |= old!=seen[j];
        }
    } while(changed);
    for(int j=0;j<h;++j) assert(seen[j]==eye.rows[j]);
}

int main() {
    ExpressionEngine face(skin_pixel,display_k151,track_idle,track_listening);
    DisplayOptions style;
    style.pixelSize=10;
    style.pixelGap=1;
    auto chosen=face.frame(0,{},style);
    assert(chosen.pixelSize==10 && chosen.pixelGap==1);
    ExpressionEngine smooth(skin_classic,display_k151,track_idle,track_listening);
    assert(smooth.frame(0,{},style).pixelSize==0 && smooth.frame(0,{},style).pixelGap==0);

    // Each 8x8 cell has a single shared gutter. Split through the gutter
    // and make sure even a non-black panel background gets black seams.
    pixel::Bitmap block;
    block.bounds={3,4,16,16};
    block.step=8;
    block.color=0xf000;
    block.rows[0]=block.rows[1]=3;
    for(int gap=0;gap<=2;gap++) {
        uint16_t line[7];
        for(int y=0;y<16;++y) for(int x=0;x<16;x+=7){
            const int width=std::min(7,16-x);
            for(auto& value:line)value=0xffff;
            block.paint({x+3,y+4,width,1},line,gap);
            for(int i=0;i<width;++i) {
                const bool lit=(x+i)%8<8-gap && y%8<8-gap;
                assert(line[i]==(lit?block.color:0));
            }
        }
    }
    unsigned count=0;
    for(int size=6;size<=12;++size)
    for (auto layout:{display_k151,display_square,display_round,display_portrait,display_cutout,
                       display_atom,display_cardputer,display_stick,display_watcher,display_passport}) {
        for (auto track:tracks) {
            if(track->role==Role::Setup)continue;
            for(unsigned ms=0;ms<4600;ms+=32) {
                auto frame=layoutFace(sample(*track,ms,skin_pixel),skin_pixel,layout.face,{});
                frame.pixelSize=size;
                frame.icon=track->icon;
                frame.phaseMs=ms;
                frame.iconColor=skin_pixel.indicator;
                pixel::Scene scene;
                scene.build(frame,layout);
                verify(scene.left);
                verify(scene.right);
                for(int i=0;i<scene.count;++i) {
                    const auto& sprite=scene.sprites[i];
                    assert(sprite.step>0);
                    const auto r=sprite.bounds;
                    assert(r.width*r.height==int(std::char_traits<char>::length(sprite.cells))*sprite.step*sprite.step);
                }
                ++count;
            }
        }
    }
    std::printf("%u solid pixel poses\n",count);
}
