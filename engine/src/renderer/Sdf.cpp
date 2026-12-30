#include "Vector.hpp"

namespace aster::vector {

bool analyticEye(const Eye& e) {
    return e.open == 1 && e.curvature == 0 && e.upper == 0 && e.lower == 0 && e.cut == 0;
}

namespace {
// Signed distance to a rounded box, evaluated at pixel centers in eye space.
// Only the one-pixel coverage band needs a full Euclidean distance.
float roundedCoverage(const Eye& e, float x, float y) {
    const float dx = x-e.cx, dy = y-e.cy;
    const float u = std::abs(dx*e.cosine+dy*e.sine) - e.width*.5f;
    const float v = std::abs(dy*e.cosine-dx*e.sine) - e.height*.5f;
    const float r = e.radius;
    if (std::min(u,v) <= -r)
        return std::clamp(.5f-std::max(u,v),0.f,1.f);
    const float d2 = (u+r)*(u+r)+(v+r)*(v+r);
    if (d2 >= (r+.5f)*(r+.5f)) return 0;
    if (r >= .5f && d2 <= (r-.5f)*(r-.5f)) return 1;
    return .5f+r-std::sqrt(d2);
}

// For curved, cut or blinking eyes measure distance to the same flattened
// contour as Vector. Distances beyond half a pixel saturate. Ray crossings
// give the sign, even when a concave lid crosses a row more than twice.
void contourRow(const Contour& path, float x, float y, int n, uint16_t* row,
                uint16_t color, float opacity) {
    float squared[96], hits[72];
    std::fill_n(squared,n,.25f);
    int count=0;
    Point a=path.points[path.count-1];
    for (int i=0;i<path.count;++i) {
        const Point b=path.points[i];
        const float dx=b.x-a.x,dy=b.y-a.y;
        if ((a.y>y)!=(b.y>y)) {
            const float crossing=a.x+(y-a.y)*dx/dy;
            int k=count++;
            while (k>0 && hits[k-1]>crossing) { hits[k]=hits[k-1]; --k; }
            hits[k]=crossing;
        }
        if (y+.5f>=std::min(a.y,b.y) && y-.5f<=std::max(a.y,b.y)) {
            const int first=std::max(0,int(std::ceil(std::min(a.x,b.x)-x-.5f)));
            const int end=std::min(n,int(std::floor(std::max(a.x,b.x)-x+.5f))+1);
            const float len2=dx*dx+dy*dy;
            if (first<end && len2>0) {
                const float inv=1/len2, py=y-a.y;
                for (int j=first;j<end;++j) {
                    const float px=x+j-a.x;
                    const float t=std::clamp((px*dx+py*dy)*inv,0.f,1.f);
                    const float u=px-t*dx, v=py-t*dy;
                    squared[j]=std::min(squared[j],u*u+v*v);
                }
            }
        }
        a=b;
    }
    int k=0;
    for (int j=0;j<n;++j) {
        while (k<count && hits[k]<=x+j) ++k;
        const float d=squared[j]<.25f ? std::sqrt(squared[j]) : .5f;
        const float coverage=(k&1) ? .5f+d : .5f-d;
        if (coverage>0) row[j]=blend(row[j],color,coverage*opacity);
    }
}
} // namespace

void paintSdf(const Eye& e, const Contour& path, Rect tile, uint16_t* pixels) {
    const Rect box=e.bounds;
    const int x0=std::max(box.x,tile.x), x1=std::min(box.x+box.width,tile.x+tile.width);
    const int y0=std::max(box.y,tile.y), y1=std::min(box.y+box.height,tile.y+tile.height);
    if (x0>=x1 || y0>=y1 || e.opacity<=0) return;
    const uint16_t color=pixel(e.color);
    for (int y=y0;y<y1;++y) {
        auto* row=pixels+(y-tile.y)*tile.width+(x0-tile.x);
        if (path.count) {
            for (int x=x0;x<x1;x+=96)
                contourRow(path,x+.5f,y+.5f,std::min(96,x1-x),row+(x-x0),color,e.opacity);
        } else {
            for (int x=x0;x<x1;++x) {
                const float coverage=roundedCoverage(e,x+.5f,y+.5f);
                if (coverage>0) row[x-x0]=blend(row[x-x0],color,coverage*e.opacity);
            }
        }
    }
}
} // namespace aster::vector
