#include <aster/Display.hpp>
#include "Vector.hpp"

namespace aster {
namespace {
bool contains(Rect box, int x, int y) {
    return x>=box.x && y>=box.y && x<box.x+box.width && y<box.y+box.height;
}
}
Display::Display(Panel p, DisplayOptions options) : panel_(p), style_(options) {
    radius_ = std::max(p.radius, std::clamp(options.cornerRadius,0,
                                          std::min({36,p.width/2,p.height/2})));
    style_.borderWidth = std::clamp(options.borderWidth,0,5);
}

bool Display::inside(int x, int y, int inset) const {
    if (x<inset || y<inset || x>=panel_.width-inset || y>=panel_.height-inset) return false;
    if (radius_>inset) {
        // Doubled integer coordinates evaluate the center of each pixel.
        int dx=std::max(0,2*radius_-1-2*std::min(x,panel_.width-x-1));
        int dy=std::max(0,2*radius_-1-2*std::min(y,panel_.height-y-1));
        int r=2*(radius_-inset);
        if (dx*dx+dy*dy>r*r) return false;
    }
    for (size_t i=0; i<panel_.count; ++i) {
        Rect b=panel_.cutouts[i];
        if (contains({b.x-inset,b.y-inset,b.width+2*inset,b.height+2*inset},x,y)) return false;
    }
    return true;
}

bool Display::visible(int x,int y) const { return inside(x,y,0); }

bool Display::compose(Rect tile,uint16_t* pixels,size_t capacity,Status s,uint8_t* alpha) const {
    if (!pixels || tile.x<0 || tile.y<0 || tile.width<=0 || tile.height<=0 ||
        tile.x>panel_.width-tile.width || tile.y>panel_.height-tile.height ||
        size_t(tile.width)*tile.height>capacity) return false;
    const auto bar=panel_.layout.status, label=panel_.layout.caption;
    const auto ink=vector::pixel(s.color), edge=vector::pixel(style_.borderColor);
    const bool text=style_.caption && s.text && s.textBytes>=size_t(label.width)*label.height;
    const int charge=std::clamp(s.battery,0,100);
    const int margin=bar.width>=60 ? 5 : 0;
    size_t i=0;
    for(int y=tile.y;y<tile.y+tile.height;++y) {
        for(int x=tile.x;x<tile.x+tile.width;++x,++i) {
            const bool on=visible(x,y);
            if (alpha) alpha[i]=on?255:0;
            if (!on) {pixels[i]=0;continue;}
            if (style_.borderWidth && !inside(x,y,style_.borderWidth)) {
                pixels[i]=edge;
                continue;
            }
            if (text && contains(label,x,y)) {
                auto coverage=s.text[(y-label.y)*label.width+x-label.x];
                pixels[i]=vector::blend(pixels[i],ink,coverage/255.f);
            }
            if (!contains(bar,x,y)) continue;
            int u=x-bar.x-margin, v=y-bar.y-bar.height/2+5;
            if (style_.signal && s.signal>=0 && u>=0 && u<15 && u%4<3 &&
                v>=7-2*(u/4) && v<=9) {
                pixels[i]=u/4<s.signal?ink:vector::pixel(0x405155);
            }
            int b=x-(bar.x+bar.width-margin-22);
            if (style_.battery && s.battery>=0 && b>=0 && b<22 && v>=0 && v<10) {
                if (b<20 && (b==0 || b==19 || v==0 || v==9)) pixels[i]=ink;
                if (b>=20 && v>=3 && v<7) pixels[i]=ink;
                if (v>=2 && v<8 && b>=2 && b<2+(16*charge+50)/100)
                    pixels[i]=vector::pixel(charge<=15?0xffbf66:0x86eed9);
            }
        }
    }
    return true;
}
} // namespace aster
