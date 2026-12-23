#pragma once
#include <algorithm>
#include <amber8/amber8.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <initializer_list>

namespace lake {
using Color = uint32_t;
constexpr int W=640,H=360;
constexpr Color ink=0x89ffad,bg=0x020c09;
inline double smooth(double v){
    v=std::clamp(v,0.,1.);
    return v*v*(3-2*v);
}
inline Color mix(Color a,Color b,double f){
    return amber8::blend(amber8::Color{a},amber8::Color{b},f).value();
}

struct Sun {
    double x,y;
    int radius;
    Color tint;
};

inline Sun sunAt(double hour){
    // Constant horizontal speed and a parabolic arc, independent of the text.
    const double t=(hour-12)/6;
    const double edge=std::min(1.,std::abs(t));
    const double x=320+240*t;
    const double y=23+161*t*t;
    const Color horizon=t<0?0xffce69:0xff944b;
    return {x,y,17+int(std::round(7*smooth((edge-.67)/.33))),
            mix(0xfffef1,horizon,smooth(edge))};
}
struct Frame {
    std::array<int,W> skyline{};
    int rippleStart=275;
    amber8::Canvas canvas{W,H};
    Color* pixels=canvas.data();
    void box(double x,double y,int w,int h,double a=1,Color col=ink){
        if(w<=0||h<=0||a<=0)return;
        canvas.rect({int(std::lround(x)),int(std::lround(y)),w,h},amber8::Color{col},amber8::Opacity{std::clamp(a,0.,1.)});
    }
    void text(std::string_view str,int x,int y,int z,double a=1,bool center=false,Color col=ink,int space=1){
        amber8::TextStyle style;
        style.scale=amber8::Scale{z};
        style.spacing=amber8::Spacing{space};
        style.color=amber8::Color{col};
        style.opacity=amber8::Opacity{std::clamp(a,0.,1.)};
        // Keep the original rightward half-pixel bias for odd-width labels.
        if(center&&z%2)x-=amber8::font::width(str,style)/2;
        else if(center)style.horizontal=amber8::HorizontalAlign::Center;
        canvas.text(str,amber8::Point{x,y},style);
    }
    void rightText(std::string_view str,int right,int y,int scale,Color color){
        amber8::TextStyle style;
        style.scale=amber8::Scale{scale};
        style.color=amber8::Color{color};
        style.horizontal=amber8::HorizontalAlign::Right;
        canvas.text(str,amber8::Point{right,y},style);
    }
    void moon(double angle,double opacity){
        if(opacity<=0||cos(angle)>.998)return;
        constexpr int radius=19;
        for(int y=-radius;y<=radius;y++){
            double half=sqrt(radius*radius-y*y);
            for(int x=-int(half);x<=int(half);x++){
                bool lit=(sin(angle)>0?x:-x)>=half*cos(angle);
                box(554+x,58+y,1,1,opacity,lit?0xc7f6df:bg);
            }
        }
    }

    // Looking across Elliott Bay. Draw the waterfront first so each wave
    // can sample the lights and silhouettes immediately above it.
    void seattle(double light,Color haze,const Sun& sun,double sunlight){
        constexpr int shore=268;
        constexpr Color lamps=0xffd38d;
        const auto glass=mix(0x092924,0x126374,light);
        const auto steel=mix(0x669d90,0xb5e0cf,light);
        auto cityLight=mix(lamps,haze,light);
        uint32_t seed=816;
        auto roll=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%n);};
        skyline.fill(shore);
        auto block=[&](int x,int y,int w,int h,Color color){
            box(x,y,w,h,1,color);
            for(int i=std::max(0,x);i<std::min(W,x+w);i++)skyline[i]=std::min(skyline[i],y);
        };

        // Snowfields and ridgelines beyond the low buildings.
        for(int x=0;x<W;x+=2){
            int d=std::abs(x-293);
            int top=193+std::max(0,d-11)*4/10+int(2*sin(x*.22)+sin(x*.45));
            int ridge=228+int(7*sin(x*.061)+4*sin(x*.14))+roll(3);
            if(top<ridge){
                block(x,top,2,ridge-top,mix(glass,haze,.12+.25*light));
                int snow=std::max(0,16-d/6+int(4*sin(x*.49)+4*sin(x*.21)));
                block(x,top,2,std::min(snow,ridge-top),mix(glass,0xe1fff1,.26+light*.64));
            }
            block(x,ridge,2,shore-ridge,mix(glass,haze,.12));
        }
        auto tower=[&](int x,int y,int w,int style){
            Color face=mix(glass,bg,.12*style);
            block(x,y,w,shore-y,face);
            int edge=x+w*2/3;
            box(edge,y,x+w-edge,shore-y,.48,bg);
            box(x,y,2,shore-y,.35,haze);
            box(x,y,w,1,.4,haze);
            for(int j=y+4;j<shore-2;j+=5){
                for(int i=x+3;i<x+w-2;i+=4){
                    int k=roll(16);
                    if(k<7)box(i,j,2,2,(.44+.08*k)*(1-.74*light),k<4?cityLight:ink);
                    else if(style==1)box(i,j,2,2,.18,haze);
                }
            }
        };
        for(int x=-5;x<W;){
            int w=9+roll(14),h=13+roll(26);
            if(x<205||x>340)h+=roll(22);
            tower(x,shore-h,w,1);
            x+=w+roll(5);
        }
        // Downtown, including the stepped crown of Columbia Center.
        tower(122,196,24,2);
        tower(154,210,15,3);
        tower(375,204,17,2);
        tower(397,190,25,3);
        tower(432,192,21,2);
        tower(461,170,26,3);
        tower(490,192,18,2);
        tower(519,161,24,2);
        tower(549,143,12,4);
        tower(561,122,17,5);
        tower(578,132,11,4);
        block(564,115,2,7,steel);
        box(564,114,2,2,1,0xff7959);
        tower(600,162,25,2);
        tower(620,187,21,4);
        for(int x=0;x<W;x+=18) tower(x,shore-9-roll(19),17,4);
        tower(488,214,14,1);
        for(int i=0;i<8;i++)block(494-i,190+3*i,2*i+1,3,steel);
        block(494,184,1,7,lamps);

        // Space Needle: tapered tripod, central elevator core and saucer.
        constexpr int cx=73;
        for(int y=116;y<shore;y++){
            double t=(y-157)/105.;
            int width=6+int(17*t*t)+(y<157?(157-y)/4:0);
            block(cx-2,y,5,1,glass);
            block(cx-1,y,1,1,steel);
            for(int side:{-1,1}){
                int x=cx+side*width;
                block(x-3,y,7,1,bg);
                block(x-2,y,4,1,steel);
                box(x+1,y,1,1,.45,bg);
            }
        }
        block(cx-2,185,5,10,cityLight);
        block(cx-1,50,3,39,steel);
        block(cx-2,74,5,15,steel);
        block(cx-1,48,3,3,0xff7158);
        for(int i=0;i<10;i++)block(cx-5-i*3,86+i,11+6*i,1,steel);
        block(cx-36,96,73,3,bg);
        block(cx-40,99,81,2,ink);
        for(int i=0;i<10;i++){
            int r=34-i/2;
            block(cx-r,101+i,2*r+1,1,glass);
        }
        for(int x=cx-28;x<=cx+28;x+=5)box(x,103,3,6,.95,cityLight);
        block(cx-32,111,65,2,steel);
        for(int i=0;i<8;i++)block(cx-28+2*i,113+i,57-4*i,1,i<3?glass:steel);
        block(cx-15,121,31,3,bg);
        block(cx-14,124,29,2,lamps);
        for(int x=0;x<124;x+=6)block(x,251+roll(9),6,19,bg);

        // Pier lights and the Great Wheel.
        for(int x=0;x<W;x+=6){
            int y=262+roll(3);
            box(x,y,3,2,.4+roll(6)*.1,cityLight);
        }
        for(int i=0;i<128;i++)box(365+cos(i*.04909)*18,242+sin(i*.04909)*18,2,2,.85,ink);
        for(int i=0;i<24;i++)for(int side:{-1,1})box(365+side*i/3,242+i,2,2,1,steel);
        box(0,shore-2,W,2,1,bg);

        for(int y=shore;y<H;y++){
            int d=y-shore;
            box(0,y,W,1,1,mix(glass,bg,.2+.007*d));
            for(int x=0;x<W;){
                int len=2+roll(9);
                int ray=std::clamp(x+roll(7+d/5)-3-d/10,0,W-1);
                Color reflected=pixels[(shore-1-std::min(175,d*2+roll(6)))*W+ray];
                box(x,y,len,1,(.26+roll(6)*.1)*(1-d*.007),reflected);
                x+=len+roll(4);
            }
            for(int i=0;i<5;i++){
                int x=roll(W),width=3+roll(20);
                box(x,y,width,1,.13+roll(20)*.01,haze);
            }
            if(y%3){
                auto x=sun.x+roll(41)-25;
                box(x,y,4+roll(19),1,sunlight*.7,sun.tint);
            }
        }
    }

    template<class Paint>
    static void wheel(Paint paint,double angle,Color steel,Color cityLight){
        for(int i=0;i<12;i++){
            double a=angle+i*3.14159265/6;
            for(int j=0;j<19;j++)paint(365+cos(a)*j,242+sin(a)*j,1,1,.6,steel);
            paint(364+cos(a)*19,241+sin(a)*19,3,3,.95,cityLight);
        }
    }

    void landscape(double hour,double cover=0,double phase=0){
        canvas.clear(amber8::Color{bg});
        // Restart the same random sequence so the terrain stays fixed all day.
        int64_t seed=387;
        auto rnd=[&](){seed=seed*16807%2147483647;return seed/2147483647.;};
        double light=smooth((7.5-std::abs(hour-12))/3);
        double warm=1-smooth(std::abs(std::abs(hour-12)-6)/2);
        double night=(1-smooth((light-.02)/.44))*(1-cover);
        Color gold=mix(0xffda90,0xff976c,smooth((hour-10)/4));
        Color haze=mix(0x69edd4,gold,warm);
        const Sun sun=sunAt(hour);
        const double sunlight=smooth(light*3)*(1-cover);
        for(int y=0;y<270;y+=2){
            double f=y/270.,edge=warm*exp(-pow((y-203)/62.,2));
            box(0,y,W,2,light*(.045+.6*f*f),0x52d0dc);
            box(0,y,W,2,edge*.53,gold);
        }
        for(int j=0;j<145;j++){
            int x=rnd()*W,y=rnd()*210;
            double a=(.2+rnd()*.6)*night;
            if(x>107&&x<531&&y>22&&y<183)continue;
            box(x,y,2,2,a);
            if(j%11==0){box(x-2,y,6,2,a);box(x,y-2,2,6,a);}
        }
        auto disk=[&](double x,double y,int r,double a,Color tint){
            for(int k=5;k>=0;k--){
                int radius=r+k*8;
                for(int v=-radius;v<=radius;v+=k?2:1){
                    int w=sqrt(radius*radius-v*v);
                    if(!k&&v>r*.4&&v%4==0)continue;
                    box(x-w,y+v,w*2+1,k?2:1,k?.036*a:a,tint);
                }
            }
        };
        if(sunlight>0)disk(sun.x,sun.y,sun.radius,sunlight,sun.tint);
        moon(phase,night);
        if(cover)box(0,0,W,270,cover*.32,bg);

        seattle(light,haze,sun,sunlight);
    }
};
}
