#pragma once
#include <functional>
namespace xm {
bool firstProcess();
bool requestStop();
bool stopping();
void cleanup();
bool registerKey(std::function<void()>);
bool autostart();
bool setAutostart(bool enabled);
double processCPU();
double memoryMB();
// Acquire/release on the same control thread; never inside an audio callback.
void* acquireMicDspLease();
void releaseMicDspLease(void* handle);
}

namespace xm {const void* logoBytes(int& count);}

namespace xm {const void* trayBytes(int& count);bool motionEnabled();}
