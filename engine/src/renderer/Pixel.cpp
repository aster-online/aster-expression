#include "Pixel.hpp"
#include "Vector.hpp"

namespace aster::pixel {
namespace {
int nearest(float n) { return int(std::round(n)); }

Rect place(float x,float y,int w,int h,Rect slot) {
    return {std::clamp(nearest(x-w*.5f),slot.x,slot.x+slot.width-w),
            std::clamp(nearest(y-h*.5f),slot.y,slot.y+slot.height-h),w,h};
}

// Write complete cells even when a DMA tile bisects one. No edge blending.
template<class Sample>
void blit(Rect box,int step,int gap,uint16_t color,Rect tile,uint16_t* out,Sample on) {
    // A shared black gutter on the right and bottom preserves cell pitch.
    // Tiny sprites retain at least two lit pixels when possible.
    gap=std::clamp(gap,0,std::max(0,std::min(2,step-2)));
    const int x0=std::max(box.x,tile.x), x1=std::min(box.x+box.width,tile.x+tile.width);
    const int y0=std::max(box.y,tile.y), y1=std::min(box.y+box.height,tile.y+tile.height);
    if(x0>=x1 || y0>=y1) return;
    for(int y=y0;y<y1;) {
        const int j=(y-box.y)/step, nextY=std::min(y1,box.y+(j+1)*step);
        for(int x=x0;x<x1;){
            const int i=(x-box.x)/step, nextX=std::min(x1,box.x+(i+1)*step);
            if(on(i,j)) {
                const int litX=std::clamp(box.x+(i+1)*step-gap,x,nextX);
                const int litY=box.y+(j+1)*step-gap;
                for(int v=y;v<nextY;++v) {
                    auto* row=out+(v-tile.y)*tile.width+(x-tile.x);
                    std::fill_n(row,litX-x,v<litY?color:0);
                    if(litX<nextX)std::fill_n(row+litX-x,nextX-litX,0);
                }
            }
            x=nextX;
        }
        y=nextY;
    }
}
} // namespace

void Bitmap::paint(Rect tile,uint16_t* pixels,int gap) const {
    blit(bounds,step,gap,color,tile,pixels,[&](int x,int y){return rows[y] & (1u<<x);});
}

void Sprite::paint(Rect tile,uint16_t* pixels,int gap) const {
    const int w=bounds.width/step;
    blit(bounds,step,gap,color,tile,pixels,[&](int x,int y){return cells[y*w+x]=='#';});
}

void Bitmap::build(const Eye& eye,bool left,Rect face,int cell) {
    if(eye.opacity<=0) return;
    color=vector::pixel(eye.color);
    step=std::max({cell,(eye.bounds.width+31)/32,(eye.bounds.height+31)/32});
    step=std::min({step,face.width,face.height});
    // Quantize the geometric size before rounding screen coordinates. An
    // integer damage rectangle can grow by a pixel during a slow pan.
    const float width=std::abs(eye.cosine)*eye.width+std::abs(eye.sine)*eye.height;
    const float height=std::abs(eye.sine)*eye.width+std::abs(eye.cosine)*eye.height;
    const int w=std::clamp(nearest(width/step),1,std::min(32,face.width/step));
    const int h=std::clamp(nearest(height/step),1,std::min(32,face.height/step));
    const auto fit=fitFace(face);
    const float x=fit.center_x+nearest((eye.cx-fit.center_x)/step)*step;
    const float y=fit.center_y+nearest((eye.cy-fit.center_y)/step)*step;
    bounds=place(x,y,w*step,h*step,face);

    // A wink always leaves a single solid row. Use the same silhouette for
    // both smooth backends, sampled in eye space to avoid asymmetric drift.
    if(h==1 || eye.height<step*1.8f || eye.open<.25f || (h==2 && std::abs(eye.curvature)>.5f)) {
        rows[h/2]=0xffffffffu;
        return;
    }
    vector::Contour path;
    vector::eyePath(path,eye,left);
    const float sx=width/w,sy=height/h;
    for(int j=0;j<h;++j) {
        const float v=eye.cy+(j+.5f-h*.5f)*sy;
        auto a=path.points[path.count-1];
        for(int i=0;i<path.count;++i) {
            const auto b=path.points[i];
            if((a.y>v)!=(b.y>v)) {
                const float hit=a.x+(b.x-a.x)*((v-a.y)/(b.y-a.y));
                const int n=std::clamp(nearest((hit-eye.cx)/sx+w*.5f),0,w);
                rows[j]^=n==32 ? 0xffffffffu : (1u<<n)-1;
            }
            a=b;
        }
    }
}

void Scene::paint(Rect tile,uint16_t* pixels) const {
    left.paint(tile,pixels,gap);
    right.paint(tile,pixels,gap);
    for(int i=0;i<count;++i) sprites[i].paint(tile,pixels,gap);
}

void Scene::build(const FaceFrame& f,DisplayLayout layout) {
    gap=f.pixelGap;
    const auto fit=fitFace(layout.face);
    const int cell=std::max(1,nearest(f.pixelSize*fit.scale));
    left.build(f.left,true,layout.face,cell);
    right.build(f.right,false,layout.face,cell);
    if(f.icon==Icon::None) return;
    const bool wide=layout.artwork.width>0;
    const Rect corner=wide?layout.artwork:layout.indicator;
    const float cx=wide?fit.x(125):corner.x+corner.width*.5f;
    const float cy=wide?fit.y(-63):corner.y+corner.height*.5f;
    const auto gold=vector::pixel(0xffcf55),pink=vector::pixel(0xff6e9c);
    const auto ice=vector::pixel(f.iconColor), gray=vector::pixel(0x9ebae0);
    const auto lime=vector::pixel(0x85ff90);
    const unsigned ms=f.phaseMs;
    // Two short cues in the five-second notification. Always leave a
    // readable resting glyph between actions.
    const unsigned cue=ms%2500;
    // Glyphs use smaller cells to retain counters and punctuation on compact panels.
    auto stamp=[&](Rect area,float x,float y,int size,uint16_t color,int w,const auto& mask) {
        const int h=(sizeof(mask)-1)/w;
        const int k=std::min({size,(area.width-2)/w,(area.height-2)/h});
        if(k<1 || count>=6) return;
        const Rect box=place(x,y,w*k,h*k,{area.x+1,area.y+1,area.width-2,area.height-2});
        sprites[count++]={box,k,color,mask};
        if(count==1) bounds=box;
        else {
            const int rightEdge=std::max(bounds.x+bounds.width,box.x+box.width);
            const int bottomEdge=std::max(bounds.y+bounds.height,box.y+box.height);
            bounds.x=std::min(bounds.x,box.x);bounds.y=std::min(bounds.y,box.y);
            bounds.width=rightEdge-bounds.x;bounds.height=bottomEdge-bounds.y;
        }
    };
    const int k=std::max(1,nearest(cell*.57f));
    auto icon=[&](uint16_t color,int w,const auto& mask) {
        stamp(corner,cx,cy,k,color,w,mask);
    };
    switch(f.icon) {
    case Icon::Question:
        icon(gold,7,".#####."
                    "##...##"
                    ".....##"
                    "....##."
                    "...##.."
                    "...##.."
                    "......."
                    "...##.."
                    "...##..");
        break;
    case Icon::Heart:
        stamp(corner,cx,cy,wide?std::min(5,ms%900<200?k+1:k):k,pink,9,
              ".##...##."
              "####.####"
              "#########"
              "#########"
              ".#######."
              "..#####.."
              "...###..."
              "....#....");
        break;
    case Icon::Spinner: {
        constexpr int x[]={0,2,3,2,0,-2,-3,-2}, y[]={-3,-2,0,2,3,2,0,-2};
        const int r=std::min({k,(corner.width-2)/8,(corner.height-2)/8});
        for(int j=0;j<5;++j) {
            const int i=(ms/100+8-j)%8;
            stamp(corner,cx+x[i]*r,cy+y[i]*r,r,j<3?ice:gray,2,"####");
        }
        break;
    }
    case Icon::Dots:
    case Icon::Wave:
        for(int j=0;j<3;++j) {
            const int r=std::min(k,(corner.width-2)/10);
            const bool peak=(ms/210)%3==unsigned(j);
            if(f.icon==Icon::Dots)
                stamp(corner,cx+(j-1)*3*r,cy-(peak?r:0),r,ice,2,"####");
            else if(peak) stamp(corner,cx+(j-1)*3*r,cy,r,gold,2,"##############");
            else stamp(corner,cx+(j-1)*3*r,cy,r,gold,2,"######");
        }
        break;
    case Icon::Rays:
        if(ms<880) icon(gold,9,"..#..#..."
                              "..#..#..."
                              ".....#..#"
                              "##.....#."
                              "..#......"
                              ".....###.");
        break;
    case Icon::Drop:
        stamp(layout.face,f.right.cx+42*f.right.unit,f.right.cy+27*f.right.unit,k,
              vector::pixel(0x5cbaff),5,"..#.." "..#.." ".###." ".###." "#####" "#####" ".###.");
        break;
    case Icon::Blush:
    case Icon::Tickle:
        for(const auto& e:{f.left,f.right}){
            const float side=e.cx<fit.center_x?-1:1;
            if(f.icon==Icon::Blush)
                stamp(layout.face,e.cx+side*16*e.unit,e.cy+38*e.unit,k,pink,8,
                      ".##.##.#" "##.##.##");
            else stamp(layout.face,e.cx+side*55*e.unit,e.cy,k,gold,3,"#.#" ".#." "#.#");
        }
        break;
    case Icon::Dizzy:
    case Icon::Star:
        if(f.icon==Icon::Dizzy && wide)
            stamp(corner,fit.x(-125),cy,k,gold,5,"..#.." ".###." "#####" ".###." "..#..");
        icon(gold,7,"...#..." "...#..." "..###.." "#######" "..###.." "...#..." "...#...");
        break;
    case Icon::Up:
        icon(ice,7,"...#..." "..###.." ".#####." "##.#.##" "...#..." "...#..." "...#...");
        break;
    case Icon::Mic:
        icon(gold,9,"#..###..." ".#.###..." "..#.##..." "#..#.#..#" "#.###...#"
                    ".#...#.#." "..####..." "....#..#." "..#####.#");
        break;
    case Icon::Cloud:
        icon(gray,11,"....###...." "...#...#..." "..#.....##." ".#.......#."
                     "#.........#" "#.........#" ".#########.");
        icon(gold,9,"#........" ".#......." "..#......" "...#....." "....#...."
                    ".....#..." "......#.." ".......#." "........#");
        break;
    case Icon::Alert:
    case Icon::Server:
        if((cue>=120 && cue<270) || (cue>=400 && cue<550))
            icon(gold,4,".##." "####" "####" ".##." ".##." "...." ".##." ".##.");
        else icon(gold,2,"##" "##" "##" "##" "##" ".." "##" "##");
        break;
    case Icon::Broken:
    case Icon::Speaker:
        icon(gold,11,"....#......" "...##.#...#" "#####..#.#." "#####...#.."
                     "#####..#.#." "...##.#...#" "....#......");
        break;
    case Icon::Cross:
        if(cue<420 && cue>=100)
            stamp(corner,cx+(cue<210?-1:cue<310?1:-1)*std::min(k,2),cy,k,gold,7,
                  "##...##" "###.###" ".#####." "..###.." ".#####." "###.###" "##...##");
        else icon(gold,7,"##...##" "###.###" ".#####." "..###.." ".#####." "###.###" "##...##");
        break;
    case Icon::Battery:
        icon(gold,11,"##########." "#........#." "#.##.....##" "#.##.....##"
                     "#.##.....##" "#........#." "##########.");
        break;
    case Icon::Bolt:
        icon(lime,7,"....##." "...##.." "..##..." ".###..." "#######"
                    "...###." "...##.." "..##..." ".##....");
        break;
    case Icon::Note:
        icon(pink,7,"..#####" "..#####" "..##..." "..##..." "..##..." "####..." "####...");
        break;
    case Icon::Code:
        if(ms<180) icon(gray,11,"..#.....#.." ".#.......#." "#.........#" ".#.......#." "..#.....#..");
        else if(ms<300) icon(lime,11,"..#.....#.." ".#.......#." "#.........#" ".#.#.....#." "..#.#...#..");
        else icon(lime,11,"..#.....#.." ".#.....#.#." "#.....#...#" ".#.#.#...#." "..#.#...#..");
        break;
    case Icon::Focus:
        if(ms<160) icon(lime,9,"###...###" "#.......#" "#.......#" "........." "........."
                                "........." "#.......#" "#.......#" "###...###");
        else if(ms<320) icon(lime,9,"###...###" "#.......#" "#.......#" "........." "..#......"
                                     "...#....." "#.......#" "#.......#" "###...###");
        else icon(lime,9,"###...###" "#.......#" "#.....#.#" ".....#..." "..#.#...."
                    "...#....." "#.......#" "#.......#" "###...###");
        break;
    case Icon::Check:
        if(ms<130) icon(lime,9,"........." "........." "........." "##......." ".##......" ".........");
        else if(ms<250) icon(lime,9,"........." "........." "........." "##..##..." ".#####..." "..###....");
        else if(ms<360) icon(lime,9,"........." "......##." ".....###." "##..###.." ".#####..." "..###....");
        else icon(lime,9,".......##" "......###" ".....###." "##..###.." ".#####..." "..###....");
        break;
    case Icon::Alarm: {
        // Two ringing bursts. Alternate the bells and feet around a fixed dial.
        const int beat=(ms%1250)/105;
        if(beat==0 || beat==3)
            icon(gold,9,"##......." "##.#####." "..#.#..##" ".#..#..#." ".#..##.#."
                        ".#.....#." "..#...#.." ".#.###..." "......#..");
        else if(beat==1 || beat==4)
            icon(gold,9,".......##" ".#####.##" "##..#.#.." ".#..#..#." ".#..##.#."
                        ".#.....#." "..#...#.." "...###.#." "..#......");
        else icon(gold,9,".##...##." "##.###.##" "..#.#.#.." ".#..#..#." ".#..##.#."
                    ".#.....#." "..#...#.." "...###..." "..#...#..");
        break;
    }
    case Icon::Clock: {
        const int hand=cue/625;
        if(hand==1)icon(gold,9,"..#####.." ".#.....#." "#.......#" "#.......#" "#...###.#"
                               "#...#...#" "#...#...#" ".#.....#." "..#####..");
        else if(hand==2)icon(gold,9,"..#####.." ".#.....#." "#.......#" "#.......#" "#.###...#"
                                    "#...#...#" "#...#...#" ".#.....#." "..#####..");
        else if(hand==3)icon(gold,9,"..#####.." ".#.....#." "#...#...#" "#...#...#" "#.###...#"
                                    "#.......#" "#.......#" ".#.....#." "..#####..");
        else icon(gold,9,"..#####.." ".#.....#." "#...#...#" "#...#...#" "#...###.#"
                    "#.......#" "#.......#" ".#.....#." "..#####..");
        break;
    }
    case Icon::Sun:
        if((ms/250)%2)icon(gold,9,"..#...#.." "........." "#..###..#" "..#####.." "..#####.."
                                  "..#####.." "#..###..#" "........." "..#...#..");
        else icon(gold,9,"....#...." ".#.....#." "...###..." "..#####.." "#.#####.#"
                    "..#####.." "...###..." ".#.....#." "....#....");
        break;
    case Icon::Page:
        if(cue<210)icon(gray,7,"#######" "#.....#" "#.###.#" "#.....#" "#.....#"
                                "#.....#" "#.....#" "#.....#" "#######");
        else if(cue<460)icon(gray,7,"#######" "#.....#" "#.###.#" "#.....#" "#.###.#"
                                    "#.....#" "#.....#" "#.....#" "#######");
        else icon(gray,7,"#######" "#.....#" "#.###.#" "#.....#" "#.###.#"
                    "#.....#" "#.##..#" "#.....#" "#######");
        break;
    case Icon::Mail:
        if(cue>=520 && cue<1100)
            icon(gold,9,"....#...." "..##.##.." ".#.....#." "#########" "#.......#"
                        "#.......#" "#.......#" "#.......#" "#########");
        else if(cue>=300 && cue<520)
            icon(gold,9,"....#...." "..##.##.." "#########" "#.......#" "#.......#" "#.......#" "#########");
        else icon(gold,9,"#########" "##.....##" "#.#...#.#" "#..#.#..#" "#...#...#" "#.......#" "#########");
        break;
    case Icon::Sleep:
        icon(gray,9,"....#####" ".......#." "......#.." ".....#..." "....#####"
                    "###......" "..#......" ".#......." "###......");
        break;
    case Icon::None: break;
    }
}
} // namespace aster::pixel
