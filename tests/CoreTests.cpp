#include "Dsp.h"
#include "Pipe.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <new>
#include <thread>
#include <limits>
#include <stdexcept>
#include <string_view>

using namespace xm;
static thread_local bool track=false;
static thread_local int allocations=0;
void* operator new(std::size_t n) {
    if (track) ++allocations;
    if (auto* p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
static void check(bool ok, const char* name) {
    if(!ok) throw std::runtime_error(name);
    std::cout<<"[PASS] "<<name<<std::endl;
}
static Config alone(int id) {
    Config c;
    c.count=1; c.order[0]=id; c.enabled[id]=true;
    return c;
}
static double response(Config c, double hz, float scale=0.1f, int secs=1) {
    Engine e;
    double power=0;
    for(int j=0;j<100*secs;++j){
        Block b;
        for(int i=0;i<N;++i) b[i]=scale*float(std::sin(2*pi*hz*(j*N+i)/rate));
        e.run(c,b);
        if(j>=100*secs-50) for(auto v:b) power+=v*v;
    }
    return 10*std::log10(std::max(1e-20,power/(12000*scale*scale)));
}
static int soak(int seconds,bool pace) {
    Engine e; Config c;
    c.enabled.fill(true);
    Block b;
    double energy=0,peak=0,slow=0;
    int missed=0;
    using Clock=std::chrono::steady_clock;
    auto t0=Clock::now();
    for(int j=0;j<seconds*100;++j) {
        for(int i=0;i<N;++i) {
            const double t=double(j*N+i)/rate;
            b[i]=float(.08*std::sin(t*2*pi*179)*(.55+.45*std::cos(t*7))+.02*std::sin(t*2*pi*50)+.008*std::sin(t*2*pi*1053));
        }
        const auto start=Clock::now();
        track=true; e.run(c,b); track=false;
        const auto duration=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        slow=std::max(slow,duration); missed+=duration>=10;
        for(float s:b) {
            if(!std::isfinite(s)||std::abs(s)>1) return 3;
            energy+=s*s;
            peak=std::max(peak,double(std::abs(s)));
        }
        if(pace) std::this_thread::sleep_until(t0+std::chrono::milliseconds(10*(j+1)));
    }
    double wall=std::chrono::duration<double>(Clock::now()-t0).count();
    std::cout<<"audio_s="<<seconds<<" wall_s="<<wall<<" max_block_ms="<<slow<<" over_10ms="<<missed
             <<" new_calls="<<allocations<<" peak="<<peak<<" rms="<<std::sqrt(energy/(seconds*rate))<<"\n";
    return allocations==0 && energy>0?0:4;
}
int main(int argc,char** argv) try {
    if(argc==2 && std::string_view(argv[1])=="--soak") return soak(1800,false);
    if(argc==2 && std::string_view(argv[1])=="--pace") return soak(1800,true);
    check(rnnoise_get_frame_size()==N,"RNNoise frames");
    Config c; Engine e; Block b{};
    for(int i=0;i<100;++i) e.run(c,b);
    check(std::all_of(b.begin(),b.end(),[](auto x){return std::abs(x)<1e-6f;}),"silence");
    b.fill(.37f); c.bypass=true; e.run(c,b); check(b[100]==.37f,"exact bypass");
    c=alone(Eq); c.bands[5]={1000,6,1};
    check(std::abs(response(c,1000)-6)<0.05,"EQ gain at 1 kHz");
    check(std::abs(response(c,60))<.1,"EQ selectivity");
    check(response(alone(Hum),50)<-35,"50 Hz rejection");
    check(std::abs(response(alone(Hum),1000))<.1,"notch passband");
    check(response(alone(High),15)<-20,"high pass");
    check(response(alone(Gate),1000,.0001f)<-30,"gate");
    c=alone(Gate);
    c.value[Gate]=-40;
    c.gateHysteresis=6;
    c.gateAttack=200;
    c.gateHold=0;
    b.fill(.011f);
    e.run(c,b);
    for(int i=0;i<25;++i){b.fill(.008f);e.run(c,b);}
    check(b.back()>.0079f,"gate retains speech between thresholds during attack");
    c.bypass=true;
    e.run(c,b);
    c.bypass=false;
    b.fill(.008f);
    e.run(c,b);
    check(b.back()==0,"gate requires fresh opening after bypass");
    c=alone(Expander);
    for(int i=0;i<30;++i){b.fill(0);e.run(c,b);}
    c.enabled[Expander]=false;
    e.run(c,b);
    c.enabled[Expander]=true;
    b.fill(.03f);
    e.run(c,b);
    check(b.front()==.03f,"expander starts at unity after reactivation");
    check(response(alone(Comp),1000,.8f)<-4,"compression");
    check(response(alone(Agc),1000,.03f,4)>2,"AGC gain");
    check(response(alone(Agc),1000,.0001f,2)<.2,"AGC noise floor");
    b.fill(.99f); c=alone(Limit); e.run(c,b);
    check(*std::max_element(b.begin(),b.end())<=.892f,"limiter ceiling");
    b.fill(0); b[123]=.9f; e.run(alone(Click),b); check(std::abs(b[123])<.5f,"short click");
    b[77]=std::numeric_limits<float>::quiet_NaN(); e.run(alone(Eq),b);
    check(std::isfinite(b[77]),"non-finite input");
    c=Config{}; c.order[1]=c.order[0]; check(!valid(c),"duplicate filter rejected");
    c=Config{}; c.bands[3].q=0; check(!valid(c),"invalid Q rejected");
    c=Config{}; c.value[Gate]=std::numeric_limits<float>::infinity();check(!valid(c),"invalid threshold rejected");
    for (int i=0;i<12;++i) check(valid(preset(i)),"factory preset");
    check(!preset(4).active(Gate)&&preset(4).value[TrimGain]>=6&&preset(4).value[Denoise]<20,"quiet speech path");
    check(!preset(5).active(Gate)&&preset(5).value[Click]==100,"keyboard preset");
    for(int i:{4,5,8,9,10}){
        auto vocal=preset(i);
        check(!vocal.active(Denoise)&&!vocal.active(Gate)&&!vocal.active(Click)&&!vocal.active(Expander)&&vocal.order[vocal.count-1]==Limit,"natural path");
    }
    const auto closeVoice=preset(11);
    check(closeVoice.active(Denoise)&&closeVoice.active(Gate)&&closeVoice.active(TrimGain)&&closeVoice.active(Limit)&&!closeVoice.active(RoomEcho)&&closeVoice.order[closeVoice.count-1]==Limit,"close voice preset");
    check(speechMakeupTarget(.06f,.02f,.95f,4)>1.5f&&speechMakeupTarget(.06f,.02f,.95f,4)<1.6f,"speech recovery cap");
    check(speechMakeupTarget(.06f,.02f,.2f,6)==1&&speechMakeupTarget(.001f,.0001f,.95f,6)==1&&speechMakeupTarget(.05f,.06f,.95f,6)==1&&speechMakeupTarget(.06f,.02f,.95f,0)==1,"no makeup for noise silence or already loud speech");
    check(response(alone(Notch),3200)<-30,"manual feedback notch");
    check(response(alone(Optical),1000,.7f)<-5,"opto level");
    check(response(alone(Upward),1000,.01f)>3,"quiet sustain");
    check(response(alone(Upward),1000,.0001f)<.1,"lift noise floor");
    c=alone(VoicePitch);c.value[VoicePitch]=12;
    int crossings=0;float lastSample=0;
    for(int j=0;j<110;++j){
        for(int i=0;i<N;++i)b[i]=float(.2*std::sin(2*pi*200*(j*N+i)/rate));
        e.run(c,b);
        for(float sample:b){if(j>=10&&lastSample<=0&&sample>0)++crossings;lastSample=sample;}
    }
    check(std::abs(crossings-400)<=1,"voice octave up");
    c=alone(TrimGain);c.value[TrimGain]=6;check(std::abs(response(c,1000)-6)<.05,"gain stage");
    check(response(alone(Expander),1000,.0001f)<-12,"expander attenuation");
    c=alone(RoomEcho);c.echoDelay=50;c.echoFeedback=0;c.value[RoomEcho]=20;
    b.fill(0);b[13]=.5f;e.run(c,b);
    for(int i=1;i<=5;++i){b.fill(0);e.run(c,b);if(i<5)check(b[13]==0,"echo interval");}
    check(std::abs(b[13]-.1f)<.00001f,"echo tap");
    c.echoFeedback=99;check(!valid(c),"echo feedback cap");
    c=alone(Limit); c.enabled[Eq]=true;c.order[1]=Eq;c.count=2;c.bands[5]={1000,10,1};
    auto left=response(c,1000,.6f);std::swap(c.order[0],c.order[1]);
    check(left>response(c,1000,.6f)+1,"filter order");
    Pipe<int,4> fifo; int x;
    check(!fifo.pop(x)&&fifo.push(1)&&fifo.push(2)&&fifo.push(3)&&!fifo.push(4),"queue bounds");
    check(fifo.pop(x)&&x==1&&fifo.push(4)&&fifo.pop(x)&&x==2,"queue wraps");
    check(soak(5,false)==0,"all filters, finite, no C++ new");
    return 0;
} catch (const std::exception& ex){ std::cerr<<"FAILED: "<<ex.what()<<'\n';return 1; }
