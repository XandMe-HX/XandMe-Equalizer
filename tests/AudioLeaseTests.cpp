#include "Platform.h"
#include <atomic>
#include <thread>
#include <iostream>
int main(){
    auto* held=xm::acquireMicDspLease();
    if(!held)return 1;
    std::atomic<bool> blocked{false};
    std::thread contender([&]{
        auto* h=xm::acquireMicDspLease();
        blocked=!h;
        xm::releaseMicDspLease(h);
    });
    contender.join();
    xm::releaseMicDspLease(held);
    if(!blocked)return 2;
    std::atomic<bool> recovered{false};
    std::thread successor([&]{
        auto* h=xm::acquireMicDspLease();
        recovered=h!=nullptr;
        xm::releaseMicDspLease(h);
    });
    successor.join();
    if(!recovered)return 3;
    std::cout<<"Windows DSP arbitration contention/release PASS\n";
}
