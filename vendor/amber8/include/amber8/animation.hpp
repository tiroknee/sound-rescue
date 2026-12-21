#pragma once
#include <algorithm>
#include <cstdint>

namespace amber8 {
// Monotonic milliseconds supplied by the host. Deadlines stay anchored to
// start time, including when the requested rate doesn't divide 1000.
class Animation {
    std::uint64_t start_ = 0;
    unsigned rate_ = 1, duration_ = 0, next_ = 0;
    bool running_ = false;
public:
    void start(std::uint64_t now, unsigned fps, unsigned durationMs) {
        start_ = now;
        rate_ = std::clamp(fps,1u,1000u);
        duration_ = durationMs;
        next_ = 0;
        running_ = true;
    }
    // Retime future samples on the original timeline without restarting.
    void setRate(std::uint64_t now, unsigned fps) {
        if (!running_) return;
        rate_=std::clamp(fps,1u,1000u);
        auto age=now>=start_ ? now-start_ : 0;
        if (age>=duration_) { next_=duration_; return; }
        auto frame=age*rate_/1000;
        next_=unsigned(std::min<std::uint64_t>(duration_,((frame+1)*1000+rate_-1)/rate_));
    }
    void stop() { running_ = false; }
    bool running() const { return running_; }

    // -1 means no deadline. Zero means draw now.
    int waitMs(std::uint64_t now) const {
        if (!running_) return -1;
        auto age = now >= start_ ? now-start_ : 0;
        return age >= next_ ? 0 : int(next_-age);
    }
    // Deliver the latest due sample once, including the exact end state.
    bool tick(std::uint64_t now, unsigned& positionMs) {
        if (waitMs(now) != 0) return false;
        auto age = now >= start_ ? now-start_ : 0;
        if (age >= duration_) {
            positionMs = duration_;
            stop();
        } else {
            auto frame = age*rate_/1000;
            positionMs = unsigned((frame*1000+rate_-1)/rate_);
            next_ = unsigned(std::min<std::uint64_t>(duration_,((frame+1)*1000+rate_-1)/rate_));
        }
        return true;
    }
};
}
