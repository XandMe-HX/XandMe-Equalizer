#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <string>
#include <functional>
#include "Platform.h"
namespace xm {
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
bool registerKey(std::function<void()> call,unsigned key) {
    toggle=std::move(call);
    if(sink)UnregisterHotKey(sink,724);
    else {
    WNDCLASSW desc{};desc.lpfnWndProc=receive;desc.hInstance=GetModuleHandleW(nullptr);
    desc.lpszClassName=L"XandMeEQ.Key";
    RegisterClassW(&desc);
    sink=CreateWindowExW(0,desc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,desc.hInstance,nullptr);
    }
    return sink&&RegisterHotKey(sink,724,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,key);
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

#include "PluginIPC.h"
#include <new>
namespace xm {
static std::wstring pluginMapName(const wchar_t* token){return std::wstring(L"Local\\XandMeEQ.Plugin.")+token;}
PluginTransport::~PluginTransport(){close();}
bool PluginTransport::create(const wchar_t* token){
    close();auto name=pluginMapName(token);
    HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(sizeof(PluginExchange)),name.c_str());
    if(!h)return false;
    if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(h);return false;}
    map=h;
    exchange=static_cast<PluginExchange*>(MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,sizeof(PluginExchange)));
    if(!exchange){close();return false;}
    new (exchange) PluginExchange{};
    return true;
}
bool PluginTransport::open(const wchar_t* token){
    close();auto name=pluginMapName(token);
    map=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name.c_str());
    if(!map)return false;
    exchange=static_cast<PluginExchange*>(MapViewOfFile(map,FILE_MAP_ALL_ACCESS,0,0,sizeof(PluginExchange)));
    if(!exchange){close();return false;}
    return true;
}
bool PluginTransport::launch(const wchar_t* token){
    if(!exchange)return false;
    wchar_t path[32768]{};auto n=GetModuleFileNameW(nullptr,path,32768);
    if(!n||n>=32768)return false;
    std::wstring cmd=L"\""+std::wstring(path,n)+L"\" --plugin-worker "+token;
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    job=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!job||!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))return false;
    if(!CreateProcessW(path,cmd.data(),nullptr,nullptr,FALSE,CREATE_SUSPENDED,nullptr,nullptr,&si,&pi))return false;
    process=pi.hProcess;
    if(!AssignProcessToJobObject(job,process)){TerminateProcess(process,1);CloseHandle(pi.hThread);return false;}
    ResumeThread(pi.hThread);CloseHandle(pi.hThread);return true;
}
bool PluginTransport::alive() const{return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
void PluginTransport::terminateForTest(){if(process){TerminateProcess(process,0xEE);WaitForSingleObject(process,1000);}}
void PluginTransport::close(){
    if(process){
        if(exchange)exchange->commands.fetch_or(4,std::memory_order_release);
        if(WaitForSingleObject(process,500)==WAIT_TIMEOUT)TerminateProcess(process,1);
        WaitForSingleObject(process,500);CloseHandle(process);process=nullptr;
    }
    if(job){CloseHandle(job);job=nullptr;}
    if(exchange){UnmapViewOfFile(exchange);exchange=nullptr;}
    if(map){CloseHandle(map);map=nullptr;}
}
}
