#include "Vector.hpp"

namespace aster::vector {
void Contour::curve(Point p, Point q, Point end, int steps) {
    const auto start = points[count-1];
    for (int i=1;i<=steps;++i) {
        const float t=float(i)/steps, u=1-t;
        const float a=u*u*u, b=3*t*u*u, c=3*u*t*t, d=t*t*t;
        line({a*start.x+b*p.x+c*q.x+d*end.x,a*start.y+b*p.y+c*q.y+d*end.y});
    }
}

// Interpolate the rounded rectangle toward an 88 x 80 smile in design space.
// Blink compresses the completed contour before rotation, including the lids.
void eyePath(Contour& path, const Eye& eye, bool left) {
    const float b=eye.width/2, h=eye.height/(2*eye.open);
    const float r=std::min({eye.radius,b,h}), d=b-r, a=std::abs(eye.curvature);
    const float k=.552285f;
    auto morph=[&](float x,float y,float u,float v){
        return Point{x+(u*b/44-x)*a,y+(v*h/40-y)*a};
    };
    // Spread the lower arc early, so a small smile has no central notch.
    const float spread=std::min(1.f,a*4.f);
    const float toe=d+(b*.60f-d)*spread;
    path.line(morph(-b,-h+r,-44,3));
    path.curve(morph(-b,-h+r*(1-k),-44,-23),morph(-b+r*(1-k),-h,-25,-40),morph(-d,-h,0,-40));
    path.line(morph(d,-h,0,-40));
    path.curve(morph(b-r*(1-k),-h,25,-40),morph(b,-h+r*(1-k),44,-23),morph(b,-h+r,44,3));
    path.line(morph(b,h-r,44,3));
    if (a>0) path.curve(morph(b,h-r,44,18),morph(b,h-r,44,28),morph(b,h-r,41,35),5);
    path.curve(morph(b,h-r*(1-k),40,38),morph(toe+(b-toe)*k,h,39,38),morph(toe,h,37,36),10);
    path.curve(morph(toe/2,h,17,10),morph(-toe/2,h,-17,10),morph(-toe,h,-37,36),18);
    path.curve(morph(-toe-(b-toe)*k,h,-39,38),morph(-b,h-r*(1-k),-40,38),morph(-b,h-r,-41,35),10);
    if (a>0) path.curve(morph(-b,h-r,-44,28),morph(-b,h-r,-44,18),morph(-b,h-r,-44,3),5);
    // Clamp the top of the silhouette to a mirrored cubic eyelid.
    for (int i=0;i<path.count;++i) {
        auto& p=path.points[i];
        if (eye.cut > 0) {
            const float t=std::clamp(.5f+(left?-p.x:p.x)/(2*b),0.f,1.f);
            const float lid=eye.cut*t*t*(2.64f-1.64f*t);
            p.y=std::max(p.y,-h+lid);
        }
        p.y=std::clamp(p.y,h*(2*eye.upper-1),h*(1-2*eye.lower));
        const float y=p.y*eye.open*(eye.curvature<0?-1:1);
        p={eye.cx+p.x*eye.cosine-y*eye.sine,eye.cy+p.x*eye.sine+y*eye.cosine};
    }
}

// Use extra vertical samples on thin eyelids. Work in short
// spans so the scratch overhead is independent of display and tile width.
void Contour::paint(Rect tile,uint16_t* buffer,Rect bounds,uint16_t color,float alpha) const {
    const int x0=std::max(tile.x,bounds.x), y0=std::max(tile.y,bounds.y);
    const int x1=std::min(tile.x+tile.width,bounds.x+bounds.width);
    const int y1=std::min(tile.y+tile.height,bounds.y+bounds.height);
    if (x1<=x0 || y1<=y0) return;
    const int quality=bounds.height<=14 ? 12 : 3;
    for (int y=y0;y<y1;++y) {
        for (int x=x0;x<x1;x+=128) {
            const int n=std::min(x1-x,128);
            float cover[128]{};
            for (int j=0;j<quality;++j) {
                const float v=y+(j+.5f)/quality;
                float hits[72];
                int used=0;
                Point a=points[count-1];
                for(int m=0;m<count;++m) {
                    const auto b=points[m];
                    if ((a.y>v)!=(b.y>v)) {
                        const float u=a.x+(b.x-a.x)*((v-a.y)/(b.y-a.y));
                        int pos=used++;
                        while(pos && hits[pos-1]>u) {hits[pos]=hits[pos-1];--pos;}
                        hits[pos]=u;
                    }
                    a=b;
                }
                for (int m=1;m<used;m+=2) {
                    float lo=std::max(0.f,hits[m-1]-x), hi=std::min(float(n),hits[m]-x);
                    if (lo>=hi) continue;
                    for(int i=int(lo);i<hi;++i)
                        cover[i]+=std::min(hi,float(i+1))-std::max(lo,float(i));
                }
            }
            auto* out=buffer+(y-tile.y)*tile.width+(x-tile.x);
            for(int i=0;i<n;++i) out[i]=blend(out[i],color,cover[i]*(alpha/quality));
        }
    }
}
} // namespace aster::vector
