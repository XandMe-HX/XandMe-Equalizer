#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <string>
#include <functional>
#include "Platform.h"
namespace xm {
static constexpr wchar_t micDspMutex[]=L"Local\\XandMe.AudioDSP.v1";
void* acquireMicDspLease(){
    HANDLE h=CreateMutexW(nullptr,FALSE,micDspMutex);
    if(!h)return nullptr;
    const DWORD result=WaitForSingleObject(h,0);
    // DSP state is never shared: a fresh engine is safe after a crashed owner.
    if(result==WAIT_OBJECT_0||result==WAIT_ABANDONED)return h;
    CloseHandle(h);return nullptr;
}
void releaseMicDspLease(void* handle){
    if(!handle)return;
    ReleaseMutex(static_cast<HANDLE>(handle));
    CloseHandle(static_cast<HANDLE>(handle));
}
static constexpr wchar_t eventName[]=L"Local\\XandMeEQ.8D11F6.Quit";
static constexpr wchar_t runPath[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static constexpr wchar_t product[]=L"XandMe Equalizer";
static HANDLE signalHandle=nullptr;
static HWND sink=nullptr;
static std::function<void()> toggle;
static LRESULT CALLBACK receive(HWND w,UINT m,WPARAM p,LPARAM l) {
    if(m==WM_HOTKEY&&p==724&&toggle){toggle();return 0;}
    return DefWindowProcW(w,m,p,l);
}
bool registerKey(std::function<void()> call) {
    toggle=std::move(call);
    WNDCLASSW desc{};desc.lpfnWndProc=receive;desc.hInstance=GetModuleHandleW(nullptr);
    desc.lpszClassName=L"XandMeEQ.Key";
    RegisterClassW(&desc);
    sink=CreateWindowExW(0,desc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,desc.hInstance,nullptr);
    return sink&&RegisterHotKey(sink,724,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'B');
}
bool firstProcess(){
    signalHandle=CreateEventW(nullptr,TRUE,FALSE,eventName);
    return signalHandle && GetLastError()!=ERROR_ALREADY_EXISTS;
}
bool stopping(){return signalHandle&&WaitForSingleObject(signalHandle,0)==WAIT_OBJECT_0;}
bool requestStop(){
    HANDLE h=OpenEventW(EVENT_MODIFY_STATE,FALSE,eventName);
    if(!h)return GetLastError()==ERROR_FILE_NOT_FOUND;
    bool ok=SetEvent(h)!=0;CloseHandle(h);return ok;
}
void cleanup(){
    if(sink){UnregisterHotKey(sink,724);DestroyWindow(sink);sink=nullptr;}
    toggle={};if(signalHandle){CloseHandle(signalHandle);signalHandle=nullptr;}
}
static std::wstring command(){
    wchar_t path[32768]{};
    auto n=GetModuleFileNameW(nullptr,path,32768);
    return L"\""+std::wstring(path,n)+L"\" --tray";
}
bool autostart(){
    wchar_t value[32768]{};DWORD size=sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER,runPath,product,RRF_RT_REG_SZ,nullptr,value,&size)==ERROR_SUCCESS&&value==command();
}
bool setAutostart(bool enabled){
    auto cmd=command();
    if(!enabled)return !autostart()||RegDeleteKeyValueW(HKEY_CURRENT_USER,runPath,product)==ERROR_SUCCESS;
    return cmd.size()<260&&RegSetKeyValueW(HKEY_CURRENT_USER,runPath,product,REG_SZ,cmd.c_str(),DWORD((cmd.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
double processCPU(){
    FILETIME a,b,k,u;
    if(!GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u))return -1;
    auto seconds=[](FILETIME t){return double((static_cast<ULONGLONG>(t.dwHighDateTime)<<32)|t.dwLowDateTime)*1.e-7;};
    return seconds(k)+seconds(u);
}
double memoryMB(){
    PROCESS_MEMORY_COUNTERS c{};c.cb=sizeof(c);
    return GetProcessMemoryInfo(GetCurrentProcess(),&c,c.cb)?double(c.WorkingSetSize)/1000000.0:-1;
}
}

namespace xm {
const void* logoBytes(int& count) {
    HRSRC res=FindResourceW(nullptr,MAKEINTRESOURCEW(102),MAKEINTRESOURCEW(10));
    if(!res){count=0;return nullptr;}
    count=int(SizeofResource(nullptr,res));
    return LockResource(LoadResource(nullptr,res));
}
}

namespace xm {
const void* trayBytes(int& count) {
    HRSRC resource=FindResourceW(nullptr,MAKEINTRESOURCEW(103),MAKEINTRESOURCEW(10));
    if(!resource){count=0;return nullptr;}
    count=int(SizeofResource(nullptr,resource));
    return LockResource(LoadResource(nullptr,resource));
}
bool motionEnabled(){
    BOOL allowed=TRUE;
    return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allowed,0)&&allowed;
}
}
