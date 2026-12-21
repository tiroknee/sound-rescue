#pragma once
#include <algorithm>

namespace amber8 {
// One controller per animation workload. The host supplies elapsed wall time,
// process CPU time and completed frame intervals. No clock or platform APIs.
class AdaptiveRate {
    int limit_, fps_;
    double budget_;
public:
    explicit AdaptiveRate(double budgetPct=25, int refreshHz=60)
        : limit_(std::clamp(refreshHz,1,60)), fps_(std::min(5,limit_)),
          budget_(std::clamp(budgetPct,1.,100.)) {}
    int fps() const { return fps_; }
    double budget() const { return budget_; }
    void observe(double elapsedMs,double cpuMs,unsigned frames) {
        if (elapsedMs<2000 || cpuMs<0 || !frames) return;
        double delivered=frames*1000./elapsedMs;
        // Ignore a single interval of timing jitter. Avoid retrying an
        // unsustainable cadence for the rest of this calibration session.
        if ((frames+1)*1000. < .97*fps_*elapsedMs)
            limit_=std::min(limit_,std::max(1,int(delivered)));
        double used=cpuMs*100./elapsedMs;
        // Leave 3% of the budget in reserve when increasing the rate.
        int estimate=int(std::min(double(limit_),fps_*budget_*.97/std::max(.001,used)));
        if (used>budget_ || estimate>fps_) fps_=std::max(1,estimate);
        fps_=std::min(fps_,limit_);
    }
};
}
