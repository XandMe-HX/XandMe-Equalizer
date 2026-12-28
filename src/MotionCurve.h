#pragma once
#include <algorithm>
namespace xm {
struct MotionCurve {
    static float ease(double elapsed,double duration) noexcept {
        const float t=std::clamp(float(elapsed/duration),0.f,1.f);
        return 1.f-(1.f-t)*(1.f-t);
    }
    static float alpha(double elapsed,double delay) noexcept {
        return .82f+.18f*ease(elapsed-delay,160.);
    }
    static float magnet(float position,float size) noexcept {
        if(size<=0.f)return 0.f;
        return std::clamp((position/size-.5f)*4.f,-2.f,2.f);
    }
};
}
