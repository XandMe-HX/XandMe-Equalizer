#include "DirectMicWire.h"
#include <memory>
#include <iostream>
using namespace xm::direct;
int main(){
    auto r=std::make_unique<Ring>();init(*r);Pump p;p.begin(*r,1,123);
    std::array<float,frames> a{};
    if(p.pull(a,100)!=0||r->h.enabled)return 1;
    for(auto rate0:{44100u,48000u}){
        r->h.publisher++;r->h.micRate=rate0;r->h.micTick=100;r->h.micPos=micCapacity-100;
        if(p.pull(a,99)!=0||!p.primed)return 2; // tolerate publisher tick racing ahead by 1 ms
        const auto generation=p.generation;
        for(int b=0;b<4;++b){
            auto pos=r->h.micPos;for(uint32_t i=0;i<rate0/100;++i){auto& pair=r->clean[(pos+i)&(micCapacity-1)];pair[0]=pair[1]=.125f;}
            r->h.micPos+=rate0/100;r->h.micTick+=10;
            if(p.pull(a,r->h.micTick)!=int(rate0/100)||a[0]!=.125f)return 3;
            a.fill(.25f);if(!p.push(a,r->h.micTick))return 4;
            if(bool(r->h.enabled)!=(b==3))return 5;
            if(r->wet[(r->h.writePos-1)&(capacity-1)]!=.25f)return 6;
        }
        if(p.pull(a,r->h.micTick+151)!=0||r->h.enabled||p.generation!=generation)return 7;
    }
    r->h.cap=0;if(p.pull(a,1000)!=0||r->h.enabled)return 8;
    p.stop();if(r->h.boardPid||r->h.onlyMic||r->h.enabled)return 9;
    if(micHash(L"{ABC}")!=micHash(L"{abc}"))return 10;
    std::cout<<"PASS: 44.1/48 kHz clean ring, wrap, priming, aligned output, stale publisher and invalid header fail dry\n";
}
