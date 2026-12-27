#pragma once
#include <algorithm>
#include <cmath>
namespace xm {
// Adjust sample count by a bounded fraction of one frame. No frame deletion
// for ordinary drift. At most 0.6% adjustment, applied only to monitor playback.
struct MonitorClock {
    float filtered=2.f,fraction=0.f;
    void reset() noexcept {filtered=2;fraction=0;}
    int length(int nominal,unsigned waiting) noexcept {
        filtered+=.025f*(float(waiting)-filtered);
        const float correction=std::clamp((2.f-filtered)*.0025f,-.006f,.006f);
        fraction+=nominal*correction;
        const int delta=int(fraction);
        fraction-=delta;
        return std::max(1,nominal+delta);
    }
};
}
