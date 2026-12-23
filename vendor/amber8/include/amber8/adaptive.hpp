#pragma once
#include <algorithm>
#include <cmath>

namespace amber8 {
// One controller per workload. The host supplies timings and applies fps().
class AdaptiveRate {
public:
    struct Goals {
        double cpuTarget = 25; // Percent of one CPU core.
        int minFPS = 1;
        int maxFPS = 60;
        int sampleIntervalMs = 2000; // Minimum duration of a complete sample.
    };

private:
    Goals goals_;
    int fps_ = 5;
    bool recovering_ = false;

public:
    // Preserve the original convenience constructor and its 60 FPS ceiling.
    explicit AdaptiveRate(double budgetPct=25, int refreshHz=60)
        : AdaptiveRate(Goals{budgetPct,1,std::min(refreshHz,60)}) {}
    explicit AdaptiveRate(Goals goals) { configure(goals); }

    void configure(Goals goals) {
        goals.cpuTarget = std::isfinite(goals.cpuTarget)
                        ? std::clamp(goals.cpuTarget,1.,100.) : 25.;
        goals.maxFPS = std::clamp(goals.maxFPS,1,1000);
        goals.minFPS = std::clamp(goals.minFPS,1,goals.maxFPS);
        goals.sampleIntervalMs = std::max(1,goals.sampleIntervalMs);
        goals_ = goals;
        fps_ = std::clamp(fps_,goals_.minFPS,goals_.maxFPS);
        recovering_ = false;
    }
    Goals goals() const { return goals_; }
    int fps() const { return fps_; }
    double budget() const { return goals_.cpuTarget; }

    void observe(double elapsedMs,double cpuMs,unsigned frames) {
        if (!std::isfinite(elapsedMs) || !std::isfinite(cpuMs) ||
            elapsedMs<goals_.sampleIntervalMs || cpuMs<0 || !frames) return;
        const double delivered=frames*1000./elapsedMs;
        // Allow one frame of jitter. A delivery shortfall is temporary.
        const bool missed=delivered+1000./elapsedMs < .97*fps_;
        const double used=cpuMs/elapsedMs*100.;
        const double base=missed ? delivered : fps_;
        const double estimate=base*budget()*.97/std::max(.001,used);
        int next=int(std::min(double(goals_.maxFPS),estimate));
        if (missed) {
            next=std::min(next,int(delivered));
            recovering_=true;
        } else if (recovering_) {
            // Probe gradually after a stall instead of immediately jumping
            // back to a rate the host couldn't sustain.
            next=std::min(next,fps_+std::max(1,fps_/4));
        }
        if (missed || used>budget() || next>fps_)
            fps_=std::clamp(next,goals_.minFPS,goals_.maxFPS);
        if (fps_==goals_.maxFPS) recovering_=false;
    }
};
}
