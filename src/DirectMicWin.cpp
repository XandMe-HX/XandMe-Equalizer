#include "DirectMicWin.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
namespace xm::direct {
uint64_t tick() noexcept{return GetTickCount64();}
// No creation or endpoint registration. Only an already provisioned XandMe ring.
bool Mapping::open(const wchar_t* path,uint32_t target){
    close();auto f=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;file=f;
    BY_HANDLE_FILE_INFORMATION info{};LARGE_INTEGER size{};
    if(!GetFileInformationByHandle(file,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||
        !GetFileSizeEx(file,&size)||size.QuadPart!=sizeof(Ring)){close();return false;}
    OVERLAPPED lock{};lock.Offset=84;
    if(!LockFileEx(file,LOCKFILE_EXCLUSIVE_LOCK|LOCKFILE_FAIL_IMMEDIATELY,0,4,0,&lock)){close();return false;}
    claimed=true;
    map=CreateFileMappingW(file,nullptr,PAGE_READWRITE,0,0,nullptr);
    if(map)ring=static_cast<Ring*>(MapViewOfFile(map,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(Ring)));
    if(!ring||!valid(ring->h)){close();return false;}
    pump.begin(*ring,GetCurrentProcessId(),target);return true;
}
void Mapping::close(){
    pump.stop();if(ring){UnmapViewOfFile(ring);ring=nullptr;}if(map){CloseHandle(map);map=nullptr;}
    if(claimed){OVERLAPPED lock{};lock.Offset=84;UnlockFileEx(file,0,4,0,&lock);claimed=false;}
    if(file){CloseHandle(file);file=nullptr;}
}
}
