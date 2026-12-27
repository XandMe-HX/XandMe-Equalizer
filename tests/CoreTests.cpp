#include "Dsp.h"
#include "Pipe.h"
#include "PluginIPC.h"
#include "MonitorClock.h"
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
    for(int i=Eq3;i<KindCount;++i){c.order[c.count-1]=i;c.order[c.count++]=Limit;}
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
    b.fill(16.f);e.run(c,b);check(b[0]==1.f,"bypass output bounds");
    c=alone(Denoise);c.value[Denoise]=0;b.fill(.04f);e.run(c,b);
    check(b[0]==.04f&&b[N-1]==.04f,"zero RNNoise mix has no delay");
    c=alone(Eq); c.bands[5]={1000,6,1};
    check(std::abs(response(c,1000)-6)<0.05,"EQ gain at 1 kHz");
    check(std::abs(response(c,60))<.1,"EQ selectivity");
    check(response(alone(Hum),50)<-35,"50 Hz rejection");
    check(std::abs(response(alone(Hum),1000))<.1,"notch passband");
    check(response(alone(High),15)<-20,"high pass");
    check(response(alone(Gate),1000,.0001f)<-30,"gate");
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
    for (int i=0;i<presetCount;++i) check(valid(preset(i)),"factory preset");
    check(!preset(4).active(Gate)&&preset(4).value[TrimGain]>=6&&preset(4).value[Denoise]<20,"quiet speech path");
    check(!preset(5).active(Gate)&&preset(5).value[Click]==100,"keyboard preset");
    for(int i:{4,5,8,9,10}){
        auto vocal=preset(i);
        check(!vocal.active(Denoise)&&!vocal.active(Gate)&&!vocal.active(Click)&&!vocal.active(Expander)&&vocal.order[vocal.count-1]==Limit,"natural path");
    }
    check(preset(11).active(VoicePitch)&&preset(11).value[VoicePitch]>0&&preset(13).value[VoicePitch]<0&&!preset(14).active(VoicePitch),"creative pitch and radio presets");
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
    c=alone(TrimGain);c.value[TrimGain]=3;
    int d=c.duplicate(TrimGain);check(d>=KindCount&&valid(c),"duplicate instance valid");
    c.value[d]=6;check(std::abs(response(c,1000)-9)<.05,"duplicate independent gain values");
    c=alone(Eq);int eqDup=c.duplicate(Eq);auto dupParams=c.advanced(eqDup);dupParams.bands[5]={1000,8,1};c.setAdvanced(eqDup,dupParams);
    c.bands[5]={1000,-4,1};check(c.advanced(eqDup).bands[5].gain==8&&valid(c)&&std::abs(response(c,1000)-4)<.08,"duplicate EQ independent band");
    dupParams.values[0]=99;c.setAdvanced(eqDup,dupParams);check(!valid(c),"invalid duplicate parameter rejected");
    check(preset(15).active(Robot)&&preset(16).active(Reverb)&&preset(17).active(Saturate),"three creative effect presets");
    // Natural presets must not shut off quiet sustained notes; this is synthetic, not recorded voice.
    for(int p:{4,5,8,9,10})check(response(preset(p),200,.003f,2)>-4,"quiet sustained tone retained");
    c=alone(Eq3);c.eq3Gain[0]={6,0,-5};
    check(std::abs(response(c,40)-6)<.3&&std::abs(response(c,16000)+5)<.3,"3-band shelf response");
    c=alone(Polarity);b.fill(.25f);e.run(c,b);check(b[0]==-.25f,"polarity inversion");
    c=alone(Saturate);b.fill(.9f);e.run(c,b);check(std::isfinite(b[0])&&b[0]<1,"bounded saturation");
    c=alone(Speex);check(std::isfinite(response(c,1000,.03f,2)),"SpeexDSP finite output");
    c=alone(DeEss);c.value[DeEss]=-18;check(response(c,6500,.7f)<-2,"de-esser high frequency reduction");
    c=alone(Saturate);c.value[Saturate]=0;b.fill(.25f);e.run(c,b);check(b[0]==.25f,"zero saturation transparent");
    auto wire=std::make_unique<PluginExchange>();PluginPipeline pipeline;
    Block dry{},input{};dry.fill(.125f);input=dry;
    track=true;pipeline.run(*wire,input,true);track=false;
    check(input[0]==0&&allocations==0,"isolated pipeline one block priming, no new");
    PluginPacket packet;check(wire->input.pop(packet)&&packet.samples==dry,"plugin request");
    packet.samples.fill(.5f);packet.processed=true;wire->output.push(packet);input=dry;
    track=true;pipeline.run(*wire,input,true);track=false;
    check(input[0]==.5f&&allocations==0,"matching worker output, no new");
    input.fill(.3f);pipeline.run(*wire,input,false);
    check(input==dry&&pipeline.missed==1,"worker missing output uses aligned dry");
    // A worker busy with its editor/state must not falsely count a dry block as processed.
    PluginPacket busy{pipeline.next-1,{},false};busy.samples.fill(.7f);wire->output.push(busy);
    input.fill(.4f);pipeline.run(*wire,input,true);check(input[0]==.3f&&pipeline.missed==2,"busy plugin falls back to aligned dry");
    pipeline.suspend();input=dry;pipeline.run(*wire,input,false);
    check(input[0]==0,"bypass/re-enable clears prior audio");
    // Simulate independent output clocks for 30 minutes; no wall-clock wait.
    for(int nominal:{441,480})for(double ppm:{-1000.,1000.}){
        MonitorClock mc;double captureTime=0;int waiting=3,minQ=100,maxQ=0;
        for(int j=0;j<180000;++j){
            --waiting;int frames=mc.length(nominal,unsigned(std::max(0,waiting)));
            captureTime+=frames*(1+ppm/1000000.)/nominal;
            while(captureTime>=1){++waiting;captureTime-=1;}
            if(j>300){minQ=std::min(minQ,waiting);maxQ=std::max(maxQ,waiting);}
        }
        check(minQ>=1&&maxQ<=6,"monitor drift bounded over simulated 30 minutes");
    }
    check(soak(5,false)==0,"all filters, finite, no C++ new");
    return 0;
} catch (const std::exception& ex){ std::cerr<<"FAILED: "<<ex.what()<<'\n';return 1; }
