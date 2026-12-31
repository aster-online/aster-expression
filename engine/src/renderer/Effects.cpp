#include "Vector.hpp"

namespace aster::vector {
namespace {
constexpr float pi=3.14159265f;
float ramp(float x,float a,float b) {
    const float t=std::clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}
}

// Coordinates below are the 320x240 design anchors. On compact panels,
// corner motifs fit the indicator slot; cheek and side details follow the eyes.
void Effects::build(const FaceFrame& f, DisplayLayout layout, uint16_t background) {
    if (f.icon==Icon::None) return;
    const float t=f.phaseMs*.001f, pulse=std::sin(t*2.6f);
    const float u=(t-.30f)/.18f, bounce=std::exp(-u*u);
    const bool wide=layout.artwork.width>0;
    const auto area=wide?layout.artwork:layout.indicator;
    const auto fit=fitFace(layout.face);
    // The cloud is wider than the 38-unit square used by other corner icons.
    // Fit the full stroke and leave a pixel of margin for antialiasing.
    const float scale=wide ? fit.scale : f.icon==Icon::Cloud
        ? std::min((area.width-2)/43.f,(area.height-2)/38.f)
        : std::min(area.width,area.height)/38.f;
    const float ax=wide?fit.center_x+128*fit.scale:area.x+area.width*.5f;
    float ay=wide?fit.center_y-68*fit.scale:area.y+area.height*.5f;
    if(wide){
        if(f.icon==Icon::Bolt)ay+=14*scale;
        if(f.icon==Icon::Broken||f.icon==Icon::Star)ay+=6*scale;
        if(f.icon==Icon::Dizzy)ay+=7*scale;
    }
    const uint16_t gold=pixel(0xffcf72),pink=pixel(0xff8fae),lime=pixel(0x9bf3cd);
    const uint16_t gray=pixel(0x93b1b8),ice=pixel(f.iconColor);
    auto add=[&](float x,float y,float X,float Y,float width,uint16_t color,float opacity=1) {
        if (count>=40 || opacity<=0) return;
        strokes[count++]={{x,y},{X,Y},width*.5f,opacity,color};
    };
    auto line=[&](float x,float y,float X,float Y,float w,uint16_t c,float opacity=1) {
        add(ax+x*scale,ay+y*scale,ax+X*scale,ay+Y*scale,w*scale,c,opacity);
    };
    auto dot=[&](float x,float y,float r,uint16_t c,float opacity=1) {
        line(x,y,x,y,2*r,c,opacity);
    };
    auto ring=[&](float x,float y,float r,float w,uint16_t c) {
        float a=x+r,b=y;
        for(int i=1;i<=20;++i) {
            const float m=i*pi/10, X=x+r*std::cos(m),Y=y+r*std::sin(m);
            line(a,b,X,Y,w,c); a=X;b=Y;
        }
    };
    auto box=[&](float x,float y,float w,float h,float r,uint16_t c) {
        for(float v=r;v<h-r;v+=std::max(1.f,r)) line(x+r,y+v,x+w-r,y+v,2*r,c);
        line(x+r,y+h-r,x+w-r,y+h-r,2*r,c);
    };
    auto star=[&](float x,float y,float r) {
        fillColor=gold;
        // Return to the first star over the same edge to form a zero-area bridge.
        const Point origin{ax+(x+r)*scale,ay+y*scale};
        const bool joined=fill.count>0;
        if (joined) fill.line(fill.points[0]);
        fill.line(origin);
        for(int i=1;i<8;++i) {
            float a=i*pi/4,d=(i%2?.32f:1)*r;
            fill.line({ax+(x+d*std::cos(a))*scale,ay+(y+d*std::sin(a))*scale});
        }
        if (joined) fill.line(origin);
    };
    auto tick=[&](float x,float y,float s) {
        const float a=.12f+.88f*ramp(t,0,.14f),b=ramp(t,.14f,.36f);
        line(x-12*s,y,x+(-12+9*a)*s,y+9*a*s,5*s,lime);
        if(b>0)line(x-3*s,y+9*s,x+(-3+17*b)*s,y+(9-19*b)*s,5*s,lime);
    };
    const float nx=wide?-3:0,ny=wide?2:0;
    const float cue=(f.phaseMs%2500)*.001f;
    switch(f.icon) {
    case Icon::Spinner:
        for(int i=0;i<12;++i) {
            float a=(int((uint64_t(f.phaseMs)*15/1000)%12)-i)*pi/6;
            float x=std::cos(a),y=std::sin(a);
            line(10*x,10*y,15.5f*x,15.5f*y,4,ice,.15f+.85f*std::pow(1-i/12.f,1.75f));
        }
        break;
    case Icon::Dots:
        for(int i=0;i<3;++i) {
            float a=.5f+.5f*std::cos(t*2*pi/1.35f-i*2*pi/3);
            float v=a*a;
            dot(wide?-35+20*i:12*(i-1),-2-3*v,4+1.3f*v,ice,.33f+.67f*v);
        }
        break;
    case Icon::Rays:
        for(int j=0;j<3;++j) {
            const float a=(-66+30*j)*pi/180, l=14+(j==1?19:12)*(.85f+.22f*bounce);
            const float x=wide?-30:-17,y=wide?19:16;
            line(x+14*std::cos(a),y+14*std::sin(a),x+l*std::cos(a),y+l*std::sin(a),
                 5,gold,1-ramp(t,.52f,.88f));
        }
        break;
    case Icon::Blush:
    case Icon::Tickle:
        for (int s : {-1,1}) {
            const auto& e=s<0?f.left:f.right;
            if (f.icon==Icon::Blush) {
                for(int j=-1;j<=1;++j) {
                    const float x=e.cx+(s*16+j*10)*e.unit;
                    add(x-2*e.unit,e.cy+53*e.unit,x+2*e.unit,e.cy+44*e.unit,4*e.unit,pink);
                }
            } else for(int j=0;j<2;++j)
                add(e.cx+s*53*e.unit,e.cy+j*11*e.unit,e.cx+s*61*e.unit,
                    e.cy+(-4+j*14)*e.unit,4*e.unit,gold);
        }
        break;
    case Icon::Drop: {
        const float x=f.right.cx+42*f.right.unit;
        const float y=f.right.cy+(20+7*ramp(t,.16f,.95f)-2*pulse-2*std::sin(1.6f*t))*f.right.unit;
        fillColor=pixel(0x62bdf9);
        const float r=.74f*f.right.unit;
        fill.line({x,y-10*r});
        fill.curve({x-26*r,y+21*r},{x+26*r,y+21*r},{x,y-10*r},30);
        break;
    }
    case Icon::Question: {
        Contour q;
        q.line({-13,-12});
        q.curve({-12,-32},{15,-30},{14,-13},14);
        q.curve({13,-3},{0,-5},{0,6});
        // Reserve the swept bounds once. Fitting each rotated pose to an
        // integer clip would shift the entire mark by a pixel at the edge.
        const float k=std::min({scale,(area.height-3)/56.f,(area.width-3)/40.f});
        if (k<=0) break;
        const float pivotX=std::clamp(ax-(wide?10:5.5f)*k,area.x+1+13*k,area.x+area.width-1-24*k);
        const float pivotY=std::clamp(ay+(wide?33:22.5f)*k,area.y+1+51*k,area.y+area.height-1-5*k);
        // Keep the dot still. Tilt with the glance, then settle before replay.
        const float tilt=ramp(t,0,.60f)*(1-ramp(t,.60f,1.46f));
        const float a=.23f+.08f*tilt,c=std::cos(a)*k,s=std::sin(a)*k;
        auto rot=[&](Point p) {
            return Point{pivotX+p.x*c-(p.y-20)*s, pivotY+p.x*s+(p.y-20)*c};
        };
        auto p=rot(q.points[0]);
        for(int i=1;i<q.count;++i) {
            const auto b=rot(q.points[i]);
            add(p.x,p.y,b.x,b.y,8*k,gold);
            p=b;
        }
        add(pivotX,pivotY,pivotX,pivotY,9.4f*k,gold);
        break;
    }
    case Icon::Star: star(-4,wide?9:2,10+5*bounce);star(wide?-22:-13,-7,4+2*pulse);break;
    case Icon::Dizzy:
        star(wide?-249+2*pulse:-9,2+2*std::sin(4*t),10);
        star(wide?-7-2*pulse:9,2-2*std::sin(4*t),9);break;
    case Icon::Heart: {
        // Leave room for the whole float cycle inside the upper-right slot.
        const float heartScale=std::min({scale,(area.width-3)/36.f,(area.height-3)/35.f});
        const float y=ay+(wide?7.f:2.f)*heartScale;
        fillColor=pink;
        auto pt=[&](float dx,float dy) {
            return Point{ax+dx*heartScale,y+dy*heartScale};
        };
        fill.line(pt(0,12));fill.curve(pt(-37,-12),pt(-7,-23),pt(0,-10),16);
        fill.curve(pt(7,-23),pt(37,-12),pt(0,12),16);
        break;
    }
    case Icon::Wave:
        for(int i=0;i<3;++i) {
            float h=9+5*std::sin(t*10+i),x=(wide?-12:-9)+9*i,y=wide?64:0;
            line(x,y-h,x,y+h,4,gold);
        }
        break;
    case Icon::Up:
        for (int side : {-1,1}) {
            float x=wide?-128+133*side:9*side, y=(wide?54:0)-5*pulse;
            line(x-7,y+8,x,y,4,ice);line(x,y,x+7,y+8,4,ice);
        }
        break;
    case Icon::Mic:
        line(0,-9,0,-1,10,gold);
        line(-10,0,-8,6,3,gold);line(-8,6,0,9,3,gold);
        line(0,9,8,6,3,gold);line(8,6,10,0,3,gold);line(0,9,0,14,3,gold);
        // Keep the invisible clearing stroke inside the icon footprint.
        line(-13,-13,13,13,7,background);line(-15,-15,15,15,3,gold);break;
    case Icon::Cloud: {
        Contour q;
        q.line({-11,8});q.curve({-24,8},{-22,-7},{-11,-6});
        q.curve({-9,-18},{9,-18},{10,-6});q.curve({22,-7},{22,8},{12,8});
        q.line({-11,8});
        for(int i=1;i<q.count;++i) {
            auto a=q.points[i-1],b=q.points[i];line(a.x,a.y,b.x,b.y,3,gray);
        }
        line(-14,-14,13,13,7,background);line(-14,-14,13,13,3,gold);break;
    }
    case Icon::Alert:
    case Icon::Server: {
        float s=f.icon==Icon::Server?.78f:1.f,x=s<1?nx:0,y=s<1?ny:0;
        if(f.icon==Icon::Server) y-=3*std::pow(std::sin(cue*10),2.f)*(1-ramp(cue,.50f,.63f));
        line(x,y-13*s,x,y+2*s,6*s,gold);dot(x,y+11*s,3*s,gold);break;
    }
    case Icon::Broken:
    case Icon::Speaker: {
        float x=wide?0:15;
        fillColor=gold;
        for (auto p:{Point{-36,-4},Point{-29,-4},Point{-21,-12},
                     Point{-21,12},Point{-29,4},Point{-36,4}})
            fill.line({ax+(p.x+x)*scale,ay+p.y*scale});
        line(wide?-8:3,-8,wide?8:16,8,4,gold);
        line(wide?-8:3,8,wide?8:16,-8,4,gold);break;
    }
    case Icon::Cross: {
        const float x=nx+3*std::sin(cue*24)*(1-ramp(cue,.14f,.50f));
        line(x-6,ny-6,x+6,ny+6,3.2f,gold);line(x-6,ny+6,x+6,ny-6,3.2f,gold);break;
    }
    case Icon::Battery:
        box(-16,-8,30,16,4,gold);box(-13,-5,24,10,2,background);
        box(-11,-3,5,6,2,gold);line(15,-2,15,2,3,gold);break;
    case Icon::Bolt:
        fillColor=lime;
        for (auto p : {Point{5,-17-4*bounce},Point{-12,3},Point{-2,3},
                       Point{-5,17},Point{12,-3},Point{2,-3}})
            fill.line({ax+p.x*scale,ay+p.y*scale});
        break;
    case Icon::Note: {
        float y=2+2*std::sin(t*5.61f);
        dot(-8,y+6,6,pink);line(-3,y+6,-3,y-16,4,pink);line(-3,y-16,9,y-12,5,pink);break;
    }
    case Icon::Check: tick(nx,ny-2.34f*bounce,.78f);break;
    case Icon::Focus: ring(nx,ny,15.6f,1.56f,lime);tick(nx,ny-2.34f*bounce,.78f);break;
    case Icon::Code:
        for(int side:{-1,1}) {
            float x=nx+(side<0?-15:12);
            line(x,ny-5,x+side*6,ny,2.4f,gray);line(x+side*6,ny,x,ny+5,2.4f,gray);
        }
        tick(nx-1,ny,.546f);break;
    case Icon::Alarm: {
        // Ring in short bursts. Keep the dial legible between swings.
        const float phase=std::min(t,.70f);
        const float angle=.22f*std::sin(phase*36)*(1-ramp(phase,.24f,.64f));
        const float c=std::cos(angle),s=std::sin(angle);
        auto arm=[&](float x,float y,float X,float Y,float width) {
            line(nx+x*c-y*s,ny+x*s+y*c,nx+X*c-Y*s,ny+X*s+Y*c,width,gold);
        };
        ring(nx,ny,10.6f,2.8f,gold);
        arm(0,-6,0,0,2.5f);
        arm(0,0,5,2,2.5f);
        for (int side : {-1,1}) {
            arm(7*side,-14,13*side,-9,4.8f);
            arm(6*side,9,9*side,13,3.2f);
        }
        break;
    }
    case Icon::Clock: {
        const float a=2*pi*cue/2.5f;
        ring(nx,ny,11,2.34f,gold);
        line(nx,ny,nx+6*std::sin(a),ny-6*std::cos(a),2.34f,gold);
        line(nx,ny,nx+5.5f,ny+2.34f,2.34f,gold);break;
    }
    case Icon::Sun:
        dot(nx,ny,5.46f,gold);
        for(int j=0;j<8;++j) {
            float a=j*pi/4+t,x=std::cos(a),y=std::sin(a);
            line(nx+9.36f*x,ny+9.36f*y,nx+12.48f*x,ny+12.48f*y,2.34f,gold);
        }
        break;
    case Icon::Page:
        box(nx-10,ny-12.5f,20,26,3,ice);box(nx-8,ny-10,16,21,1.8f,background);
        for(int j=0;j<3;++j) {
            const float w=ramp(cue,.19f*j,.19f*(j+1));
            if(w>0)line(nx-5,ny-5.5f+5.46f*j,nx-5+(j==2?6:10)*w,ny-5.5f+5.46f*j,1.6f,ice);
        }
        break;
    case Icon::Mail: {
        float y=ny-4.68f*bounce;
        box(nx-12.5f,y-7.8f,25,16.4f,3,gold);
        const float open=ramp(cue,.5f,.75f)*(1-ramp(cue,1.1f,1.35f));
        const float flap=y+1.56f-8.5f*open;
        line(nx-10,y-4.68f,nx,flap,2.34f,background);
        line(nx,flap,nx+10,y-4.68f,2.34f,background);
        if(open>0) {
            line(nx-12,y-6,nx,y-6-8*open,2.5f,gold);
            line(nx,y-6-8*open,nx+12,y-6,2.5f,gold);
        }
        break;
    }
    case Icon::Sleep:
        for(int j=0;j<2;++j) {
            float x=wide?-43+j*17:-15+j*14,y=(wide?39-18*j:2-8*j)+3*pulse;
            float d=j?11:7;
            line(x,y,x+d,y,2.5f,gray);line(x+d,y,x,y+d,2.5f,gray);
            line(x,y+d,x+d,y+d,2.5f,gray);
        }
        break;
    case Icon::None: break;
    }
    // A single clip per effect keeps moving decorations off labels and cutouts.
    Rect clip=area;
    if(!wide && (f.icon==Icon::Blush || f.icon==Icon::Tickle || f.icon==Icon::Drop))
        clip=layout.face;
    int x0=clip.x+clip.width,y0=clip.y+clip.height,x1=clip.x,y1=clip.y;
    for(int i=0;i<count;++i) {
        const auto& s=strokes[i];
        const float r=s.radius+1;
        x0=std::min(x0,int(std::floor(std::min(s.a.x,s.b.x)-r)));
        x1=std::max(x1,int(std::ceil(std::max(s.a.x,s.b.x)+r)));
        y0=std::min(y0,int(std::floor(std::min(s.a.y,s.b.y)-r)));
        y1=std::max(y1,int(std::ceil(std::max(s.a.y,s.b.y)+r)));
    }
    for(int i=0;i<fill.count;++i) {
        const auto p=fill.points[i];
        x0=std::min(x0,int(std::floor(p.x)));y0=std::min(y0,int(std::floor(p.y)));
        x1=std::max(x1,int(std::ceil(p.x)));y1=std::max(y1,int(std::ceil(p.y)));
    }
    // Shift the motif intact when a legacy host has a smaller drawing area.
    if (x1>x0 && y1>y0) {
        const float dx=std::max(0,clip.x-x0)-std::max(0,x1-clip.x-clip.width);
        const float dy=std::max(0,clip.y-y0)-std::max(0,y1-clip.y-clip.height);
        auto move=[&](Point& p) {p.x+=dx; p.y+=dy;};
        for(int i=0;i<fill.count;++i) move(fill.points[i]);
        for(int i=0;i<count;++i) {move(strokes[i].a);move(strokes[i].b);}
        x0+=dx;x1+=dx;y0+=dy;y1+=dy;
    }
    x0=std::max(x0,clip.x);y0=std::max(y0,clip.y);
    x1=std::min(x1,clip.x+clip.width);y1=std::min(y1,clip.y+clip.height);
    if(x0<x1 && y0<y1) bounds={x0,y0,x1-x0,y1-y0};
}

void Effects::paint(Rect tile,uint16_t* buffer) const {
    if (fill.count) fill.paint(tile,buffer,bounds,fillColor,1);
    for(int i=0;i<count;++i) {
        const auto& s=strokes[i];
        const float dx=s.b.x-s.a.x,dy=s.b.y-s.a.y,len=dx*dx+dy*dy;
        const float radius=s.radius+.5f;
        const int x0=std::max({tile.x,bounds.x,int(std::floor(std::min(s.a.x,s.b.x)-radius))});
        const int x1=std::min({tile.x+tile.width,bounds.x+bounds.width,int(std::ceil(std::max(s.a.x,s.b.x)+radius))});
        const int y0=std::max({tile.y,bounds.y,int(std::floor(std::min(s.a.y,s.b.y)-radius))});
        const int y1=std::min({tile.y+tile.height,bounds.y+bounds.height,int(std::ceil(std::max(s.a.y,s.b.y)+radius))});
        for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x) {
            float u=x+.5f-s.a.x,v=y+.5f-s.a.y;
            float t=len>0 ? std::clamp((u*dx+v*dy)/len,0.f,1.f) : 0;
            u-=dx*t;v-=dy*t;
            float coverage=std::clamp(radius-std::sqrt(u*u+v*v),0.f,1.f)*s.opacity;
            auto& p=buffer[(y-tile.y)*tile.width+x-tile.x];
            p=blend(p,s.color,coverage);
        }
    }
}
} // namespace aster::vector
