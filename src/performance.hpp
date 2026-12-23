#pragma once
#include "lake.hpp"
#include <amber8/adaptive.hpp>

namespace rescue {
struct Performance {
    using Goals=amber8::AdaptiveRate::Goals;
    static constexpr Goals desktop{75,45,60,1000},pi{85,30,60,1000};
    amber8::AdaptiveRate rate;
    bool visible=false;
    unsigned frames=0;
    std::string label="FPS --  CPU --%";
    uint64_t start;
    double cpuStart;

    Performance(Goals goals,uint64_t now,double cpuMs)
        :rate(Goals{goals.cpuTarget,goals.maxFPS,goals.maxFPS,goals.sampleIntervalMs}),
         start(now),cpuStart(cpuMs){
        // configure retains the initial 60 FPS when we unlock the lower rates.
        rate.configure(goals);
    }
    template<class Clock>
    void sample(uint64_t now,Clock cpuClock){
        double elapsed=(now-start)*1e-6;
        if(elapsed<rate.goals().sampleIntervalMs)return;
        double cpu=cpuClock();
        label="FPS "+std::to_string(std::lround(frames*1000./elapsed))+"  CPU ";
        if(cpuStart>=0&&cpu>=cpuStart){
            rate.observe(elapsed,cpu-cpuStart,frames);
            label+=std::to_string(std::lround((cpu-cpuStart)*100./elapsed))+"%";
        }else label+="--%";
        start=now;
        cpuStart=cpu;
        frames=0;
    }
    void draw(lake::Frame& f)const{
        if(!visible)return;
        int w=amber8::font::width(label)+16;
        f.box(632-w,71,w,15,.9,0x020c09);
        f.rightText(label,624,75,1,lake::ink);
    }
};
}
