#pragma once
#include <functional>
namespace xm {
bool firstProcess();
bool requestStop();
bool stopping();
void cleanup();
bool registerKey(std::function<void()>,unsigned key);
bool autostart();
bool setAutostart(bool enabled);
double processCPU();
double memoryMB();
}

namespace xm {const void* logoBytes(int& count);}

namespace xm {const void* trayBytes(int& count);bool motionEnabled();}
