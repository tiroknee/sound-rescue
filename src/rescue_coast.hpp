#pragma once
#include "lake.hpp"

namespace rescue {
constexpr int width=12*lake::W;

namespace coast {
// The camera moves three world pixels per shoreline pixel. Anchor the
// original Seattle artwork at the east edge of the expanded panorama.
constexpr int stride=lake::W+(width-lake::W)/3;
constexpr int join=stride-2*lake::W;
constexpr int shore=268,bridge=505,road=178;
constexpr lake::Color shadow=0x061713,pine=0x102d29,glass=0x225048,
                      steel=0x52968b,lamp=0xffd38d,ice=0x9ccfc6;
inline const char* location(double x){
    if(x<770)return "SUQUAMISH";
    if(x<1650)return "AGATE PASS";
    if(x<2850)return "BAINBRIDGE ISLAND";
    if(x<3920)return "EAGLE HARBOR";
    if(x<5110)return "PUGET SOUND";
    if(x<6180)return "DISCOVERY PARK";
    return "SEATTLE";
}

struct Coast {
    std::vector<lake::Color> pixels=std::vector<lake::Color>(stride*lake::H);
    uint32_t seed=1984;
    int roll(int n){seed=seed*1664525u+1013904223u;return (seed>>8)%n;}
    void box(int x,int y,int w,int h,lake::Color color){
        int l=std::max(0,x),r=std::min(stride,x+w);
        if(l>=r)return;
        for(int j=std::max(0,y);j<std::min(lake::H,y+h);++j)
            std::fill(pixels.begin()+stride*j+l,pixels.begin()+stride*j+r,color);
    }
    void line(int x,int y,int endX,int endY,lake::Color color,int weight=1){
        int dx=endX-x,dy=endY-y,n=std::max({1,std::abs(dx),std::abs(dy)});
        for(int i=0;i<=n;++i)box(x+dx*i/n,y+dy*i/n,weight,weight,color);
    }
    void range(){
        // Broken snow line, then two overlapping foothills. Leave a channel
        // between the headlands for the freighter and orcas.
        for(int x=0;x<join+88;x+=2){
            double west=1-lake::smooth(x/1730.);
            double ridge=.56+.21*sin(x*.038)+.09*sin(x*.097)+.055*sin(x*.23);
            double open=lake::smooth((x-1280)/130.)*lake::smooth((1740-x)/120.);
            int height=35+int((40+95*west)*ridge)+roll(5);
            double blend=lake::smooth((x-1620)/86.);
            int local=x-join;
            height+=int(blend*(58+17*sin(local*.024)+8*sin(local*.083)+3*sin(local*.47)-height));
            int top=shore-height;
            box(x,top,2,height,0x345653);
            int snow=height-96+int(8*sin(x*.21))+roll(8);
            if(snow>0){
                box(x,top,2,snow,0x669894);
                box(x,top,2,1+snow/3+roll(1+snow/3),ice);
            }
            int far=int((46+12*cos(x*.052)+14*sin(x*.017)+roll(4))*(1-.82*open));
            if(x<1650)box(x,shore-far,2,far,0x1e403e);
            double harbor=lake::smooth((x-980)/80.)*lake::smooth((1310-x)/80.);
            int hill=int((34+12*sin(x*.033)+10*cos(x*.013)+roll(4))*(1-open)*(1-.65*harbor));
            hill+=int(blend*(24+16*cos(local*.031)+3*cos(local*.56)-hill));
            if(hill>0){
                box(x,shore-hill,2,hill,pine);
                if(x%6==0){
                    int size=std::min(hill,6+roll(16));
                    for(int j=0;j<size;++j)box(x-j/5,shore-hill-size+j,1+2*(j/5),2,pine);
                }
            }
        }
    }
    void pier(int x,int y,int w){
        box(x,y,w,3,shadow);
        box(x,y,w,1,steel);
        for(int j=0;j<w;j+=10)box(x+j,y,2,shore-y,shadow);
    }
    void house(int x,int y,int w,int h){
        box(x,y-h,w,h,shadow);
        box(x,y-h,2,h,glass);
        for(int j=0;j<w/3;++j)box(x+j,y-h-j,w-2*j,1,0x38554e);
        box(x+w-4,y-h-6,2,5,shadow);
        for(int j=3;j<w-2;j+=5)box(x+j,y-h+3,2,3,roll(3)?lamp:steel);
    }
    void marina(){
        // Suquamish waterfront and long public dock.
        for(int x=8;x<280;x+=18+roll(15)){
            int width=13+roll(7);
            house(x,shore,width,8+roll(12));
        }
        pier(188,254,145);
        for(int x=190;x<326;x+=26){
            box(x,243,1,11,steel);
            box(x-1,242,3,2,lamp);
        }
        for(int x=673;x<1040;x+=33+roll(54)){
            int width=14+roll(8);
            house(x,shore,width,9+roll(12));
            pier(x+11,263,21);
        }
        // Slip, covered passenger ramp, ferry and moored sailboats.
        for(int x=1046;x<1280;x+=16+roll(9)){
            int width=14+roll(9);
            house(x,shore,width,13+roll(15));
        }
        pier(1024,259,248);
        for(int x=1018;x<1145;x+=12+roll(12)){
            int h=14+roll(24);
            box(x,263-h,1,h,ice);
            line(x-6,262,x,266-h,steel);
            line(x+6,262,x,268-h,glass);
            box(x-7,262,15,2,ice);
            box(x-5,264,11,2,shadow);
        }
        line(1190,242,1263,253,shadow,6);
        line(1190,241,1263,252,ice,2);
        for(int x:{1249,1261})box(x,236,3,32,steel);
        for(int i=0;i<6;++i)box(1267+i,262+i,82-2*i,1,shadow);
        box(1269,253,78,10,steel);
        box(1269,260,78,3,pine);
        for(int x=1272;x<1346;x+=4)box(x,255,2,3,lamp);
        for(int x:{1277,1328}){
            box(x,247,12,6,glass);
            box(x-1,246,14,1,ice);
        }
        box(1304,243,2,10,ice);
    }
    void agate(){
        // The through truss stands clear of the far shore.
        int l=bridge-180;
        for(int x:{l,l+60,l+300,l+360}){
            box(x-5,road,10,shore-road,shadow);
            box(x-4,road,2,shore-road,steel);
            box(x-9,road+5,18,5,glass);
        }
        for(int x=l;x<l+360;x+=20){
            int h=std::min({39,10+(x-l)/2,10+(l+360-x)/2});
            int next=std::min({39,10+(x+20-l)/2,10+(l+340-x)/2});
            line(x,road-h,x+20,road-next,shadow,4);
            line(x,road-h,x+20,road-next,steel,2);
            line(x,road-h,x+10,road,glass,2);
            line(x+10,road,x+20,road-next,steel,2);
            line(x,road-h,x,road,shadow,2);
            line(x,road+3,x+10,road+12,shadow,2);
            line(x+10,road+12,x+20,road+3,shadow,2);
        }
        box(l,road+12,362,2,glass);
        box(l-16,road,394,5,shadow);
        box(l-16,road,394,1,ice);
        for(int side:{-1,1}){
            int end=bridge+side*180;
            for(int j=0;j<95;++j){
                int h=88-j*4/5+roll(4);
                box(end+side*j,shore-h,1,h,pine);
            }
            for(int j=0;j<21;++j)box(end-side*j,road+6+j*4,1,84-j*4,shadow);
            for(int j=0;j<68;++j){
                int h=9+roll(11);
                box(end+side*j,road+j*4/5-h,1,h+9,glass);
            }
            line(end,road,end+side*59,road+40,shadow,4);
            line(end,road,end+side*59,road+40,steel);
        }
    }
    void reflections(){
        for(int y=shore;y<lake::H;++y){
            int d=y-shore;
            auto base=lake::mix(0x0b3534,lake::bg,.2+.007*d);
            for(int x=0;x<join+88;){
                int len=2+roll(10);
                int ray=std::max(0,x+roll(8+d/4)-d/8);
                auto reflected=pixels[(shore-1-2*d-roll(6))*stride+ray];
                box(x,y,len,1,lake::mix(base,reflected,(.28+roll(6)*.1)*(1-d*.007)));
                x+=len;
                int gap=roll(4);
                box(x,y,gap,1,base);
                x+=gap;
            }
            for(int j=0;j<14;++j){
                int x=roll(join);
                box(x,y,4+roll(19),1,lake::mix(base,0xff976c,.13));
            }
        }
    }
};

inline std::vector<lake::Color> extend(const std::vector<lake::Color>& original,double stars){
    Coast c;
    for(int y=0;y<shore;++y)c.box(0,y,join+110,1,original[std::min(y,208)*1280+205]);
    for(int i=0;i<300;++i){
        int x=c.roll(join);
        int y=c.roll(160);
        auto sky=c.pixels[y*stride+x];
        c.box(x,y,1,1,lake::mix(sky,steel,stars));
    }
    c.range();
    c.marina();
    c.agate();
    c.reflections();
    for(int y=0;y<lake::H;++y)for(int x=0;x<1280;++x){
        auto& p=c.pixels[y*stride+join+x];
        p=lake::mix(p,original[y*1280+x],y<shore?1.:lake::smooth(x/88.));
    }
    return std::move(c.pixels);
}

inline void activity(lake::Frame& f,int offset,double time){
    int span=bridge-offset;
    if(span>-200&&span<840){
        for(int i=0;i<7;++i){
            int dir=i%2?1:-1;
            int x=span+dir*(int(fmod(time*(14+i)+i*137,356.))-178);
            f.box(x-4,road-3,9,3,1,shadow);
            f.box(x-2,road-5,5,2,1,steel);
            f.box(x+dir*4,road-3,2,2,1,lamp);
        }
        for(int side:{-1,1}){
            int x=span+side*120;
            f.box(x,road-43,3,3,fmod(time,1.4)<.8?1:.25,0xff9554);
            f.box(x,road+16,3,3,1,side<0?0xff945c:0x77ffb3);
        }
    }
    int ship=1510-offset+int(67*sin(.09*time));
    if(ship<-340||ship>980)return;
    for(int j=0;j<11;++j)f.box(ship-61+j,271+j,122-2*j,1,1,j<8?shadow:0x98543c);
    for(int i=0;i<6;++i)for(int j=0;j<1+i%3;++j){
        f.box(ship-31+i*14,265-j*6,13,6,1,(i+j)%2?glass:0x834b37);
        f.box(ship-31+i*14,265-j*6,13,1,1,steel);
    }
    f.box(ship-52,249,16,22,1,ice);
    f.box(ship-55,249,22,5,1,pine);
    for(int j=0;j<5;++j)f.box(ship-54+4*j,250,2,2,1,lamp);
    f.box(ship-45,239,1,10,1,ice);
    f.box(ship-52,282,90,1,.75,steel);
    // A small pod surfaces in the middle distance, behind rescue targets.
    for(int i=0;i<2;++i){
        double u=fmod(time+6.5+i*8.9,10.);
        if(u>1.7)continue;
        int x=1610-offset+int(68*u)-i*36,y=295+i*5;
        if(u<1.25){
            double angle=1.2*(u-.625);
            double height=65*u*(1.25-u);
            auto mark=[&](int dx,int dy,int size,lake::Color color){
                int py=y+int(dx*sin(angle)+dy*cos(angle)-height+3);
                if(py<y)f.box(x+dx*cos(angle)-dy*sin(angle),py,size,std::min(size,y-py),1,color);
            };
            for(int j=-14;j<=10;++j){
                int r=int(4*sqrt(1.-pow((j+2)/13.,2)));
                for(int k=-r;k<=r;++k)mark(j,k,2,k>=2?ice:lake::bg);
            }
            for(int j=0;j<7;++j)mark(-j/2,-3-j,2,lake::bg);
            for(int j=-4;j<=4;++j)mark(-13-std::abs(j)/2,j,2,lake::bg);
            mark(6,-1,2,0xdefff1);
        }
        if(u<.25||u>1.1)for(int j=0;j<9;++j)
            f.box(x-12+3*j,y-int(7*std::abs(sin(j+u*8))),2,2,1,ice);
        f.box(x-12,y,24,1,.8,ice);
    }
}
} // namespace coast
} // namespace rescue
