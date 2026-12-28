#pragma once
// Protocol based on Onion Board micring.py v2, pinned in REFERENCES.md.
// This host-side adapter never reads the post-effect WASAPI capture.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace xm::direct {
constexpr uint32_t magic=0x434d424f, version=2, rate=48000, capacity=65536, micCapacity=32768, frames=480;
constexpr uint64_t positionLimit=1ull<<52;
struct Header {
    uint32_t magicValue,versionValue,rateValue,cap;
    uint64_t writePos,boardTick;
    uint32_t enabled,mode;float gain,micGain;
    uint32_t micCap;int32_t publisher;
    uint64_t micPos;uint32_t micRate,lead;
    uint64_t micTick;uint32_t effectVersion,boardPid,syncSeq,pad;
    uint64_t syncWp,syncMic;uint32_t onlyMic;
};
struct Ring {
    Header h;
    std::array<std::byte,4096-sizeof(Header)> slots;
    float wet[capacity];
    float clean[micCapacity][2];
};
static_assert(offsetof(Header,micPos)==56&&offsetof(Header,syncWp)==96&&offsetof(Header,onlyMic)==112);
static_assert(offsetof(Ring,wet)==4096&&offsetof(Ring,clean)==4096+capacity*4);
static_assert(sizeof(Ring)==4096+capacity*4+micCapacity*8);
static_assert(std::atomic_ref<uint64_t>::is_always_lock_free&&std::atomic_ref<uint32_t>::is_always_lock_free);
template<class T> T read(T& v) noexcept {return std::atomic_ref<T>(v).load(std::memory_order_acquire);}
template<class T> void write(T& v,T value) noexcept {std::atomic_ref<T>(v).store(value,std::memory_order_release);}
inline bool valid(Header& h) noexcept {
    return read(h.magicValue)==magic&&read(h.versionValue)==version&&read(h.rateValue)==rate&&read(h.cap)==capacity&&read(h.micCap)==micCapacity;
}
inline void init(Ring& r) noexcept {
    r.h.magicValue=magic;r.h.versionValue=version;r.h.rateValue=rate;r.h.cap=capacity;
    r.h.mode=1;r.h.gain=r.h.micGain=1.f;r.h.micCap=micCapacity;
}
inline float cleanSample(float x) noexcept{return std::isfinite(x)?std::clamp(x,-1.f,1.f):0.f;}
inline uint32_t micHash(const wchar_t* guid) noexcept {
    uint32_t h=2166136261u;
    for(;*guid;++guid){auto c=*guid;if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';h=(h^(uint32_t(c)&0xffffu))*16777619u;}
    return h?h:1;
}
// Only one writer, enforced by the Windows mapping owner before calling begin().
struct Pump {
    Ring* ring=nullptr;
    uint64_t cursor=0,wetStart=0,wetPos=0,lastMicStart=0;
    int32_t publisher=0;uint32_t sampleRate=0,generation=0;
    bool primed=false,ready=false,pending=false;
    void disable() noexcept {if(ring)write(ring->h.enabled,0u);ready=false;pending=false;}
    void begin(Ring& r,uint32_t pid,uint32_t target) noexcept {
        ring=&r;disable();primed=false;write(r.h.boardPid,pid);write(r.h.onlyMic,target);
        write(r.h.mode,1u);write(r.h.gain,1.f);write(r.h.micGain,1.f);write(r.h.lead,1440u);
    }
    void stop() noexcept {if(ring){disable();write(ring->h.boardPid,0u);write(ring->h.onlyMic,0u);}ring=nullptr;primed=false;}
    int pull(std::array<float,frames>& input,uint64_t now) noexcept {
        if(!ring||pending)return 0;
        auto& h=ring->h;
        if(!valid(h)){disable();primed=false;return 0;}
        uint64_t stamp=read(h.micTick),pos=read(h.micPos);
        uint32_t sr=read(h.micRate);int32_t owner=read(h.publisher);
        if(!stamp||(stamp>now?stamp-now>50:now-stamp>150)||!owner||(sr!=44100&&sr!=48000)||pos>positionLimit){
            disable();primed=false;return 0;
        }
        if(!primed||owner!=publisher||sampleRate!=sr||pos<cursor||pos-cursor>micCapacity/2){
            disable();publisher=owner;sampleRate=sr;cursor=pos;
            wetPos=read(h.writePos);if(wetPos>positionLimit-capacity)wetPos=0;
            wetStart=wetPos;primed=true;++generation;return 0;
        }
        auto n=sr/100;if(pos-cursor<n)return 0;
        lastMicStart=cursor;
        for(uint32_t i=0;i<n;++i){auto& pair=ring->clean[(cursor+i)&(micCapacity-1)];input[i]=.5f*(cleanSample(pair[0])+cleanSample(pair[1]));}
        if(read(h.publisher)!=owner||read(h.micRate)!=sr||read(h.micPos)<pos||read(h.micPos)-cursor>micCapacity/2){
            disable();primed=false;return 0;
        }
        cursor+=n;pending=true;return int(n);
    }
    bool push(const std::array<float,frames>& result,uint64_t now) noexcept {
        if(!ring||!pending)return false;pending=false;auto& h=ring->h;
        if(!valid(h)||read(h.publisher)!=publisher||read(h.micRate)!=sampleRate||wetPos>positionLimit-frames){
            disable();primed=false;return false;
        }
        if(wetPos==wetStart){
            auto seq=read(h.syncSeq)|1u;write(h.syncSeq,seq);
            write(h.syncWp,wetPos);write(h.syncMic,lastMicStart);write(h.syncSeq,(seq+1u)&~1u);
        }
        for(uint32_t i=0;i<frames;++i)ring->wet[(wetPos+i)&(capacity-1)]=cleanSample(result[i]);
        wetPos+=frames;write(h.writePos,wetPos);write(h.boardTick,now);
        if(wetPos-wetStart>=4*frames){write(h.enabled,1u);ready=true;}
        return true;
    }
};
}
