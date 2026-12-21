#pragma once
#include "font.hpp"
#include "color.hpp"
#include <algorithm>

namespace amber8::font {
enum class Weight { Regular, Bold };

namespace detail {
// One row per byte, including the descender row. Latin accents may use all eight.
struct Letter {
    std::uint8_t rows[8]{};
    bool on(int x,int y) const {
        return x>=0 && x<5 && y>=0 && y<8 && (rows[y] & (16>>x));
    }
};

// Extra ink at 1x. The narrow counters need different treatment from open stems.
inline const char* accents(char ch) {
    switch (ch) {
    case 'M': return "03030 00200 01010 02020 05050 06060 06060";
    case 'W': return "06060 06060 05050 02020 01010 02020 30203";
    case 'm': return "00000 00000 00203 02020 03010 03010 03010";
    case '8': return "30003 06040 05030 30003 05030 06040 30003";
    case '@': return "30003 05030 02000 02000 02000 05000 30002";
    case '0': return "30003 06040 04000 01010 00040 06040 30003";
    case 'B': return "00004 06030 06030 00003 06030 06030 00004";
    case 'e': return "00000 00000 30003 05020 00000 06000 30002";
    default: return nullptr;
    }
}

inline int edge(const Letter& g,int x,int y,const char* custom) {
    if (custom) return y<7 ? ((custom[y*6+x]-'0')*2+1)/3 : 0;
    auto stem=[&](int i){ return g.on(i,y) && (g.on(i,y-1)||g.on(i,y+1)); };
    if (g.on(x-1,y) && g.on(x+1,y)) return 1;
    if (stem(x-1) && !g.on(x-2,y)) return 4;
    if (stem(x+1) && !g.on(x+2,y) && !g.on(x-2,y)) return 3;
    return g.on(x-1,y) ? 2 : 0;
}

// Split a destination cell into solid expansion, fractional edge and remainder.
// Coverage is in eightieths: 35% horizontally and 26.25% vertically.
struct Bands {
    int cut[4], coverage[3];
    // Last occupied pixel of a straight stroke, including the quantized fringe.
    int extension() const { return cut[1] + (7*coverage[1] >= 40); }
    Bands(int scale,int fraction) {
        int extent=scale*fraction;
        cut[0]=0; cut[1]=extent/80; cut[2]=cut[1]+1; cut[3]=scale;
        coverage[0]=80; coverage[1]=extent%80; coverage[2]=0;
    }
};

inline Bands horizontalBands(int scale) { return Bands(scale,28); }
inline Bands verticalBands(int scale) { return Bands(scale,21); }

template<class Paint>
void bold(const Letter& g,char ch,int scale,bool spacing,Paint paint) {
    if (scale==1) {
        auto custom=accents(ch);
        for (int y=0;y<8;++y) for (int x=0;x<5;++x) {
            int shade=g.on(x,y) ? 7 : edge(g,x,y,custom);
            if (shade) paint(x,y,1,1,shade);
        }
        return;
    }
    const auto dx=horizontalBands(scale), dy=verticalBands(scale);
    const bool up=g.rows[7]!=0;
    for (int y=0;y<8;++y) for (int x=0;x<5+spacing;++x) {
        if (g.on(x,y)) {
            paint(x*scale,y*scale,scale,scale,7);
            continue;
        }
        // Only paint empty cells. Take the strongest contribution once so
        // adjacent strokes never accumulate opacity at a shared edge.
        int src=y+(up ? 1 : -1);
        bool left=g.on(x-1,y), vertical=g.on(x,src), corner=g.on(x-1,src);
        if (!left && !vertical && !corner) continue;
        for (int j=0;j<3;++j) for (int i=0;i<3;++i) {
            int w=dx.cut[i+1]-dx.cut[i], h=dy.cut[j+1]-dy.cut[j];
            if (!w || !h) continue;
            int a=dx.coverage[i], b=dy.coverage[j];
            int area=std::max(left ? a*80 : 0,vertical ? b*80 : 0);
            if (corner) area=std::max(area,a*b);
            int shade=(7*area+3200)/6400;
            int top=up ? scale-dy.cut[j+1] : dy.cut[j];
            if (shade) paint(x*scale+dx.cut[i],y*scale+top,w,h,shade);
        }
    }
}
}
}
