#ifdef NDEBUG
#undef NDEBUG
#endif
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace aster;
using namespace aster::assets;

static bool write(void* data,Rect r,const uint16_t* source) {
    auto* pixels=static_cast<uint16_t*>(data);
    for (int y=0;y<r.height;++y)
        std::copy_n(source+y*r.width,r.width,pixels+320*(y+r.y)+r.x);
    return true;
}

int main(){
    std::vector<uint16_t> a(320*240),b(a);
    uint16_t tile[3200];
    Surface sa{a.data(),write,tile,3200}, sb{b.data(),write,tile,3200};
    Renderer renderer(display_k151,caps_k151);
    Renderer sdf(display_k151,caps_k151,EyeBackend::Sdf);
    unsigned cases=0,changed=0;
    for(auto* track: tracks){
        if(track->role==Role::Setup) continue;
        for(int ms:{0,200,390,755,1700,3780}){
            auto frame=layoutFace(sample(*track,ms,skin_classic),skin_classic,display_k151.face,{.13f,.21f});
            renderer.setBackend(EyeBackend::Vector);
            renderer.invalidate();
            sdf.invalidate();
            assert(renderer.draw(frame,sa,0)==Result::Presented);
            assert(sdf.draw(frame,sb,0)==Result::Presented);
            // Compare coverage while allowing intentional subpixel differences.
            int diff=0,lit=0;
            for(size_t i=0;i<a.size();i++){
                const int v=(a[i]>>5)&63, d=(b[i]>>5)&63;
                diff+=std::abs(v-d);
                lit+=v;
            }
            assert(diff<.15*lit+64);
            if(a!=b)++changed;
            // A backend switch must repaint even when time and pose are frozen.
            renderer.setBackend(EyeBackend::Sdf);
            assert(renderer.draw(frame,sa,0)==Result::Presented);
            assert(a==b);
            ++cases;
        }
    }
    assert(changed>cases/2);
    std::printf("%u eye pairs, %u with different coverage\n",cases,changed);
}
