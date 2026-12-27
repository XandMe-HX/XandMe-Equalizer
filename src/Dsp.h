#pragma once
#include <rnnoise.h>
#include <speex/speex_preprocess.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <numbers>
#include <stdexcept>

namespace xm {
constexpr int rate=48000, N=480, plugins=6;
constexpr double pi=std::numbers::pi;
using Block=std::array<float,N>;
enum Filter {High,Hum,Click,Denoise,Tail,Gate,Eq,Comp,Agc,Limit,TrimGain,Expander,RoomEcho,Notch,Optical,Upward,VoicePitch,Eq3,DeEss,Speex,Polarity,Robot,Reverb,Saturate,KindCount,Builtins=KindCount+3,Max=Builtins+plugins};
struct Range { const char* name; const char* unit; float lo,hi,step,initial; };
inline constexpr Range ranges[KindCount]={
    {"High-pass","Hz",20,250,1,80}, {"Dengung 50 Hz","Q",5,60,1,22},
    {"Peredam klik","%",0,100,1,80}, {"RNNoise","%",0,100,1,100},
    {"Reduksi ekor gema","%",0,85,1,35}, {"Noise gate","dB",-75,-20,1,-52},
    {"Equalizer","dB",-15,15,.5,0}, {"Kompresor","dB",-45,0,.5,-18},
    {"AGC","dB",-35,-10,.5,-20}, {"Limiter","dB",-12,0,.5,-1},
    {"Gain","dB",-18,18,.5,0},{"Expander","dB",-75,-20,1,-56},{"Echo","%",0,40,1,12},
    {"Anti-ngiing","Hz",100,12000,1,3200},{"Opto","dB",-42,0,.5,-18},
    {"Angkat vokal","dB",0,12,.5,4},{"Ubah nada","st",-12,12,.5,0},
    {"EQ 3-band","dB",-12,12,.5,0},{"De-esser","dB",-24,0,.5,-6},
    {"SpeexDSP","dB",-60,-5,1,-20},{"Balik polaritas","%",0,100,100,100},
    {"Robot","Hz",20,120,1,35},{"Reverb","%",0,35,1,12},{"Saturasi","%",0,50,1,10}
};
struct Band { float hz=1000,gain=0,q=1; };
struct Advanced {
    std::array<float,9> values{3,5,130,120,110,70,2,145,20};
    std::array<Band,10> bands{};
};
inline constexpr const char* advancedNames[]={"Ratio","Attack (ms)","Release (ms)","Hold (ms)","Gate release (ms)","Limiter release (ms)","Expander ratio","Echo delay (ms)","Echo feedback (%)"};
inline constexpr const char* advancedNamesId[]={"Rasio","Serang (ms)","Lepas (ms)","Tahan (ms)","Lepas gate (ms)","Lepas limiter (ms)","Rasio expander","Jeda echo (ms)","Umpan balik echo (%)"};
inline constexpr float advancedLo[]={1,1,20,0,10,5,1,40,0};
inline constexpr float advancedHi[]={12,100,1000,500,800,500,8,350,65};
struct Config {
    std::array<Band,10> bands{};
    std::array<float,Max> value{};
    std::array<bool,Max> enabled{};
    std::array<int,Max> order{};
    std::array<int,Builtins-KindCount> duplicateKinds{};
    std::array<unsigned,Builtins-KindCount> generation{};
    std::array<std::array<float,3>,Builtins-KindCount+1> eq3Gain{};
    std::array<Advanced,Builtins-KindCount> duplicateAdvanced{};
    int count=VoicePitch+1;
    bool bypass=false;
    float ratio=3,attack=5,release=130;
    float gateHold=120,gateRelease=110,limitRelease=70,expandRatio=2,echoDelay=145,echoFeedback=20;
    Config() {
        constexpr float freq[]={32,64,125,250,500,1000,2000,4000,8000,16000};
        for (int i=0;i<10;++i) bands[i]={freq[i],0,1.1f};
        for (int i=0;i<Max;++i) {
            order[i]=i;
            if (i<KindCount) { value[i]=ranges[i].initial; enabled[i]=i!=Tail && i!=Agc && i<TrimGain; }
        }
        order[Limit]=TrimGain;order[TrimGain]=Expander;order[Expander]=RoomEcho;for(int i=RoomEcho;i<VoicePitch;++i)order[i]=i+1;
        order[VoicePitch]=Limit;
        duplicateKinds.fill(-1);
    }
    int index(int id) const {
        for(int i=0;i<count;++i) if(order[i]==id) return i;
        return -1;
    }
    int kind(int id) const noexcept {return id<KindCount?id:id<Builtins?duplicateKinds[id-KindCount]:-1;}
    int eq3Slot(int id) const noexcept {return id>=KindCount&&id<Builtins?id-KindCount+1:0;}
    Advanced advanced(int id) const {
        if(id>=KindCount&&id<Builtins)return duplicateAdvanced[id-KindCount];
        return {{ratio,attack,release,gateHold,gateRelease,limitRelease,expandRatio,echoDelay,echoFeedback},bands};
    }
    void applyAdvanced(const Advanced& a) {
        ratio=a.values[0];attack=a.values[1];release=a.values[2];gateHold=a.values[3];gateRelease=a.values[4];
        limitRelease=a.values[5];expandRatio=a.values[6];echoDelay=a.values[7];echoFeedback=a.values[8];bands=a.bands;
    }
    void setAdvanced(int id,const Advanced& a) {
        if(id>=KindCount&&id<Builtins)duplicateAdvanced[id-KindCount]=a;
        else applyAdvanced(a);
    }
    int duplicate(int id) {
        if(id<0||id>=Builtins||index(id)<0||count>=Max)return -1;
        const int k=kind(id);if(k<0||k>=KindCount||k==Denoise||k==Speex)return -1;
        for(int d=KindCount;d<Builtins;++d)if(index(d)<0){
            duplicateKinds[d-KindCount]=k;++generation[d-KindCount];
            duplicateAdvanced[d-KindCount]=advanced(id);value[d]=value[id];enabled[d]=enabled[id];eq3Gain[eq3Slot(d)]=eq3Gain[eq3Slot(id)];
            const int after=index(id)+1;
            for(int n=count;n>after;--n)order[n]=order[n-1];
            order[after]=d;++count;return d;
        }
        return -1;
    }
    bool active(int id) const {return !bypass && index(id)>=0 && enabled[id];}
};
inline Config preset(int p) {
    Config c;
    const float curves[8][10]={{-3,-2,0,-2,-1,0,2,2,1,0},{-4,-3,-1,-1,0,1,2,1,0,0},
        {-3,-1,1,-1.5f,-1,0,1,2,1.5f,.5f},{0,0,0,0,0,0,0,0,0,0},
        {-3,-2,0,-1,0,1,2,1,0,0},{-4,-2,-1,-1,0,0,1,1.5f,-2,-3},
        {-4,-3,-1,-2,-1,0,1,1,-1,-1},{-3,-2,0,-1,0,0,1,1,0,-1}};
    p=std::clamp(p,0,17);
    for(int i=0;i<10;++i) c.bands[i].gain=curves[p<8?p:3][i];
    // A partial mix preserves consonants even if RNNoise classifies speech as noise.
    c.enabled[Gate]=false;c.value[Denoise]=32;c.value[Gate]=-65;
    if(p==0) { c.value[Eq]=4; }
    if(p==1) { c.value[High]=95; c.value[Click]=93; c.enabled[Tail]=true; }
    if(p==2) { c.value[Eq]=4; c.value[Comp]=-21; c.ratio=3.5f; }
    if(p==3) { for(auto id:{Gate,Click,Denoise,Comp}) c.enabled[id]=false; c.value[High]=55; }
    if(p>=4){
        c.enabled[TrimGain]=true;c.value[Limit]=-2;
        c.release=140;c.value[Gate]=-68;
        if(p==4){c.value[High]=65;c.value[Denoise]=15;c.value[TrimGain]=9;c.value[Click]=70;}
        if(p==5){c.value[High]=78;c.value[Denoise]=12;c.value[TrimGain]=5;c.value[Click]=100;c.value[Comp]=-21;}
        if(p==6){c.value[High]=85;c.value[Denoise]=32;c.value[TrimGain]=6;c.enabled[Tail]=true;c.value[Tail]=63;}
        if(p==7){c.enabled[RoomEcho]=true;c.value[Denoise]=20;c.value[TrimGain]=4;c.value[RoomEcho]=16;}
    }
    if(p==4||p==5||p>=8){
        for(auto id:{Gate,Denoise,Tail,Click,Agc,Expander})c.enabled[id]=false;
        c.enabled[Comp]=p==4||p==5;
        if(p>=8){
            c.value[High]=65;c.value[TrimGain]=3;
            c.enabled[Optical]=p!=9;c.enabled[Upward]=p==10;
            c.bands[6].gain=p==9?1.f:1.5f;
            c.bands[7].gain=p==9?2.f:0.f;
            c.value[Limit]=-2;
        }
    }
    if(p>=11){
        // These are creative pitch/EQ effects, not realistic voice conversion.
        c.enabled[Optical]=false;c.enabled[Upward]=false;
        c.enabled[VoicePitch]=p!=14;c.value[VoicePitch]=p==11?3.f:p==12?-3.f:p==13?-6.f:0.f;
        c.value[TrimGain]=0;c.value[Limit]=-3;
        if(p==14){c.enabled[Comp]=true;c.value[Comp]=-24;c.ratio=4;
            c.bands[1].gain=-12;c.bands[2].gain=-9;c.bands[3].gain=-5;c.bands[6].gain=5;c.bands[8].gain=-9;c.bands[9].gain=-12;
        }
    }
    if(p>=15){
        c.enabled[VoicePitch]=false;const int effect=p==15?Robot:p==16?Reverb:Saturate;
        int at=c.index(Limit);for(int n=c.count;n>at;--n)c.order[n]=c.order[n-1];
        c.order[at]=effect;++c.count;c.enabled[effect]=true;
        c.value[effect]=p==15?35.f:p==16?15.f:18.f;
    }
    return c;
}
inline constexpr int presetCount=18;
inline bool within(float v,float lo,float hi) { return v>=lo && v<=hi; }
inline bool valid(const Config& c) {
    if(c.count<0 || c.count>Max || !within(c.attack,1,100)||!within(c.release,20,1000)||!within(c.ratio,1,12)) return false;
    if(!within(c.gateHold,0,500)||!within(c.gateRelease,10,800)||!within(c.limitRelease,5,500)
       ||!within(c.expandRatio,1,8)||!within(c.echoDelay,40,350)||!within(c.echoFeedback,0,65))return false;
    std::array<bool,Max> seen{};
    for(int n=0;n<c.count;++n) {
        int id=c.order[n];
        if(id<0 || id>=Max || seen[id]) return false;
        seen[id]=true;
    }
    for(int i=0;i<Builtins;++i) {
        int k=c.kind(i);
        if(i>=KindCount&& !seen[i])continue;
        if(k<0||k>=KindCount||(i>=KindCount&&(k==Denoise||k==Speex))||!within(c.value[i],ranges[k].lo,ranges[k].hi))return false;
    }
    for(int i=KindCount;i<Builtins;++i)if(seen[i]){
        const auto& a=c.duplicateAdvanced[i-KindCount];
        for(int j=0;j<9;++j)if(!within(a.values[j],advancedLo[j],advancedHi[j]))return false;
        for(auto b:a.bands)if(!within(b.hz,20,20000)||!within(b.gain,-15,15)||!within(b.q,.2f,12))return false;
    }
    for(auto gains:c.eq3Gain)for(float v:gains)if(!within(v,-15,15))return false;
    for(auto b:c.bands) if(!within(b.hz,20,20000)||!within(b.gain,-15,15)||!within(b.q,.2f,12)) return false;
    return true;
}
inline float linear(float db) { return std::pow(10.f,db*.05f); }
inline float decibels(float x) { return 20.f*std::log10(std::max(x,1.e-6f)); }
inline float sane(float x) {return std::isfinite(x)?std::clamp(x,-16.f,16.f):0.f;}
struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    void set(Filter type, Band b) {
        double w=2*pi*b.hz/rate, cs=std::cos(w), alpha=std::sin(w)/(2*b.q);
        double A=std::pow(10.,b.gain/40.);
        double norm=1./(1+(type==Eq?alpha/A:alpha));
        a1=-2*cs*norm; a2=2*norm-1;
        if(type==High) {b0=b2=.5*(1+cs)*norm;b1=-2*b0;}
        else if(type==Hum) {b0=b2=norm;b1=a1;}
        else {b0=(1+alpha*A)*norm;b1=a1;b2=(1-alpha*A)*norm;}
    }
    void shelf(bool upper,Band b){
        const double w=2*pi*b.hz/rate,cs=std::cos(w);
        const double A=std::pow(10.,b.gain/40.), beta=std::sqrt(2*A)*std::sin(w);
        const double p=A+1,m=A-1;
        const double a0=upper?p-m*cs+beta:p+m*cs+beta;
        if(upper){b0=A*(p+m*cs+beta)/a0;b1=-2*A*(m+p*cs)/a0;b2=A*(p+m*cs-beta)/a0;a1=2*(m-p*cs)/a0;a2=(p-m*cs-beta)/a0;}
        else{b0=A*(p-m*cs+beta)/a0;b1=2*A*(m-p*cs)/a0;b2=A*(p-m*cs-beta)/a0;a1=-2*(m+p*cs)/a0;a2=(p+m*cs-beta)/a0;}
    }
    void process(Block& b) {
        for(float& x:b) {
            double y=b0*x+z1;
            z1=b1*x-a1*y+z2; z2=b2*x-a2*y;
            x=float(y);
        }
    }
    double dbAt(double hz) const {
        const double w=2*pi*hz/rate;
        auto power=[w](double x,double y,double z) {
            return std::max(1.e-18,x*x+y*y+z*z+2*y*(x+z)*std::cos(w)+2*x*z*std::cos(2*w));
        };
        return 10*std::log10(power(b0,b1,b2)/power(1,a1,a2));
    }
};
// Two overlapping variable delays. No model, heap or background worker.
class VoiceChanger {
    std::array<float,1024> ring{};
    unsigned head=0;
    float phase=0;
    bool active=false;
    float read(float t) const noexcept {
        float d=2+960*t;
        unsigned i=unsigned(d);
        float a=ring[(head-i)&1023u];
        return a+(d-float(i))*(ring[(head-i-1)&1023u]-a);
    }
public:
    void reset() noexcept {active=false;}
    void process(Block& block,float semitones) noexcept {
        if(semitones==0){reset();return;}
        if(!active){ring.fill(0);head=0;phase=0;active=true;}
        float step=(1-std::exp2(semitones/12.f))/960.f;
        for(float& x:block){
            ring[head]=x;
            float other=phase<.5f?phase+.5f:phase-.5f;
            float t=1-std::abs(phase*2-1);
            float weight=t*t*(3-2*t);
            x=read(phase)*weight+read(other)*(1-weight);
            head=(head+1)&1023u;
            phase+=step;
            if(phase>=1)phase-=1;
            if(phase<0)phase+=1;
        }
    }
};
class Kernel {
    std::unique_ptr<DenoiseState,decltype(&rnnoise_destroy)> noise{nullptr,rnnoise_destroy};
    std::unique_ptr<SpeexPreprocessState,decltype(&speex_preprocess_state_destroy)> speex{nullptr,speex_preprocess_state_destroy};
    std::array<spx_int16_t,N> speexFrame{};
    int speexDb=0;
    std::array<Biquad,10> eq{};
    std::array<Biquad,3> eq3{};
    float essLow=0,essEnv=0,essGain=1,robotPhase=0;
    std::array<float,4096> reverb{};
    unsigned reverbHead=0;bool reverbActive=false;
    Biquad high,hum,notch;
    VoiceChanger voice;
    float optoGain=1,lift=1;
    Block history[2]{},temp{},wet{};
    int pos=0;
    float prev=0,thresholdEnv=0,open=0,compEnv=0,gain=1,tail=0;
    float smooth=1,lim=1;
    bool hasWet=false;
    std::array<float,16800> delayLine{};
    int gateRemaining=0,delayHead=0,delayCount=0;
    float expanded=1;
    static float rms(const Block& b) {
        float sum=0;for(float x:b)sum+=x*x;return std::sqrt(sum/N);
    }
    void denoise(Block& b,float mix) {
        // This pinned model delays the signal by two frames. Align the dry component.
        if(!hasWet) {
            rnnoise_init(noise.get(),nullptr);
            history[0].fill(0);history[1].fill(0);hasWet=true;
        }
        for(int i=0;i<N;++i) temp[i]=b[i]*32768;
        rnnoise_process_frame(noise.get(),wet.data(),temp.data());
        for(int i=0;i<N;++i) {
            float dry=history[pos][i];history[pos][i]=b[i];
            b[i]=sane(dry+(wet[i]/32768-dry)*mix);
        }
        pos=1-pos;
    }
    void soften(Block& b,float mix) {
        // Narrow, isolated impulses only. Do not gate sustained high frequencies.
        temp=b;
        for(int i=0;i<N-1;++i) {
            float l=i==0?prev:temp[i-1],r=temp[i+1],m=(l+r)*.5f;
            if(std::abs(temp[i]-m)>.035f+3.f*std::abs(l-r)+1.5f*std::abs(m))
                b[i]+=mix*(m-b[i]);
        }
        prev=temp.back();
    }
public:
    explicit Kernel(bool suppression=true){
        if(!suppression)return;
        noise.reset(rnnoise_create(nullptr));speex.reset(speex_preprocess_state_init(N,rate));
        if(!noise||!speex||rnnoise_get_frame_size()!=N)throw std::runtime_error("Noise processor initialization failed");
        int off=0,on=1;
        speex_preprocess_ctl(speex.get(),SPEEX_PREPROCESS_SET_DENOISE,&on);
        speex_preprocess_ctl(speex.get(),SPEEX_PREPROCESS_SET_AGC,&off);
        speex_preprocess_ctl(speex.get(),SPEEX_PREPROCESS_SET_DEREVERB,&off);
    }
    void reset() noexcept {
        eq={};eq3={};high=hum=notch=Biquad{};voice.reset();optoGain=lift=1;
        pos=0;prev=thresholdEnv=open=compEnv=tail=0;gain=smooth=lim=expanded=1;
        hasWet=false;gateRemaining=delayHead=delayCount=0;
        essLow=essEnv=robotPhase=0;essGain=1;reverbActive=false;
    }
    void prepare(const Config& c) noexcept {
        if(!c.active(VoicePitch))voice.reset();
        if(!c.active(Optical))optoGain=1;
        if(!c.active(Upward))lift=1;
        if(!c.active(Notch))notch=Biquad{};
        if(!c.active(Denoise)||c.value[Denoise]==0) hasWet=false;
        if(!c.active(RoomEcho))delayCount=0;
        if(!c.active(DeEss)){essLow=essEnv=0;essGain=1;}
        if(!c.active(Robot))robotPhase=0;
        if(!c.active(Reverb))reverbActive=false;
    }
    void process(int id,float v,const Config& c,Block& b) noexcept {
            switch(id) {
                case Eq3:{
                    eq3[0].shelf(false,{150,c.eq3Gain[0][0],.707f});
                    eq3[1].set(Eq,{1000,c.eq3Gain[0][1],.707f});
                    eq3[2].shelf(true,{6000,c.eq3Gain[0][2],.707f});
                    for(auto& filter:eq3)filter.process(b);
                    const float g=linear(v);for(auto& x:b)x*=g;break;
                }
                case DeEss:{
                    // Split near the sibilance region; attenuate only the high residual.
                    const float cut=linear(-28),minimum=linear(v);
                    for(auto& x:b){
                        essLow+=.42f*(x-essLow);float hi=x-essLow;
                        essEnv+=(std::abs(hi)-essEnv)*(std::abs(hi)>essEnv?.045f:.0012f);
                        float target=std::clamp(cut/std::max(essEnv,1.e-6f),minimum,1.f);
                        essGain+=(target-essGain)*(target<essGain?.05f:.0015f);x=essLow+hi*essGain;
                    }break;
                }
                case Speex:{
                    int db=int(v);if(db!=speexDb){speex_preprocess_ctl(speex.get(),SPEEX_PREPROCESS_SET_NOISE_SUPPRESS,&db);speexDb=db;}
                    for(int i=0;i<N;++i)speexFrame[i]=spx_int16_t(std::lrint(std::clamp(b[i],-1.f,32767.f/32768)*32768));
                    speex_preprocess_run(speex.get(),speexFrame.data());
                    for(int i=0;i<N;++i)b[i]=float(speexFrame[i])/32768;break;
                }
                case Polarity:for(auto& x:b)x=-x;break;
                case Robot: {
                    const float step=float(2*pi*v/rate);
                    for(auto& x:b){x*=std::sin(robotPhase);robotPhase+=step;if(robotPhase>=float(2*pi))robotPhase-=float(2*pi);}
                    break;
                }
                case Reverb:{
                    // Four diffuse feedback taps. Wet amount is capped to preserve intelligibility.
                    if(!reverbActive){reverb.fill(0);reverbHead=0;reverbActive=true;}
                    const float wet=v*.01f;
                    for(auto& x:b){float a=reverb[(reverbHead-1499u)&4095u],z=reverb[(reverbHead-2377u)&4095u];
                        float y=reverb[(reverbHead-3319u)&4095u],w=reverb[(reverbHead-3917u)&4095u];
                        float r=(a+z+y+w)*.25f;reverb[reverbHead]=sane(x+.53f*r);
                        x=x*(1-wet)+r*wet;reverbHead=(reverbHead+1)&4095u;}
                    break;
                }
                case Saturate:{
                    if(v==0)break;
                    const float drive=1+v*.08f;
                    for(auto& x:b){float z=x*drive;x=z/(1+std::abs(z));}break;
                }
                case Notch:notch.set(Hum,{v,0,26});notch.process(b);break;
                case VoicePitch:voice.process(b,v);break;
                case Optical:{
                    float target=linear(-.65f*std::max(0.f,decibels(rms(b))-v));
                    float speed=target<optoGain?.0015f:.00015f/(1+3*(1-optoGain));
                    for(auto& x:b){optoGain+=(target-optoGain)*speed;x*=optoGain;}
                    break;
                }
                case Upward:{
                    float db=decibels(rms(b));
                    float target=linear(std::clamp((-22-db)*.45f,0.f,v)*std::clamp((db+70)/16,0.f,1.f));
                    float speed=target>lift?.00065f:.003f;
                    for(auto& x:b){lift+=(target-lift)*speed;x*=lift;}
                    break;
                }
                case High: high.set(High,{v,0,.7071f});high.process(b);break;
                case Hum: hum.set(Hum,{50,0,v});hum.process(b);break;
                case Click: soften(b,v*.01f);break;
                case Denoise: if(v>0)denoise(b,v*.01f);break;
                case Tail: {
                    // A conservative downward expander for quiet decays, not AEC.
                    float r=rms(b);tail=std::max(r,tail*.957f);
                    float target=1-v*.01f*std::clamp(1-3*r/(tail+1.e-6f),0.f,1.f);
                    for(auto& x:b) {smooth+=(target-smooth)*(target>smooth?.02f:.003f);x*=smooth;}
                    break;
                }
                case Gate: {
                    float cut=linear(v),closeRate=1-std::exp(-4.6f/(48*c.gateRelease));
                    for(auto& x:b) {
                        thresholdEnv=std::max(std::abs(x),thresholdEnv*.9994f);
                        bool pass=thresholdEnv>cut*(open>.5f?.65f:1.f);
                        if(pass)gateRemaining=int(c.gateHold*48);
                        else if(gateRemaining>0){--gateRemaining;pass=true;}
                        open+=((pass?1.f:0.f)-open)*(pass?.02f:closeRate);
                        x*=open;
                    }
                    break;
                }
                case Eq:
                    for(int i=0;i<10;++i) {eq[i].set(Eq,c.bands[i]);eq[i].process(b);}
                    for(float mul=linear(v);auto& x:b) x*=mul;
                    break;
                case Comp: {
                    float attack=1-std::exp(-1/(48*c.attack)),release=1-std::exp(-1/(48*c.release));
                    float cut=linear(v);
                    for(float& x:b) {
                        const float a=std::abs(x);
                        compEnv+=(a-compEnv)*(a>compEnv?attack:release);
                        if(compEnv>cut) x*=std::pow(cut/compEnv,1-1/c.ratio);
                    }
                    break;
                }
                case Agc: {
                    float r=rms(b);
                    float target=r>.004f?std::clamp(linear(v)/r,.25f,4.f):1.f;
                    for(auto& x:b) {gain+=(target-gain)*(target<gain?.0008f:.000035f);x*=gain;}
                    break;
                }
                case TrimGain:{
                    const float g=linear(v);for(auto& x:b)x*=g;
                    break;
                }
                case Expander:{
                    const float level=std::clamp(rms(b)/linear(v),.00001f,1.f);
                    const float aim=std::max(.08f,std::pow(level,c.expandRatio-1));
                    for(auto& x:b){expanded+=(aim-expanded)*(aim>expanded?.012f:.00055f);x*=expanded;}
                    break;
                }
                case RoomEcho:{
                    const int delay=std::clamp(int(c.echoDelay*48),1,int(delayLine.size()));
                    for(auto& x:b){
                        int read=delayHead-delay;if(read<0)read+=int(delayLine.size());
                        float old=delayCount>=delay?delayLine[read]:0.f;
                        delayLine[delayHead]=sane(x+old*(c.echoFeedback*.01f));x+=old*(v*.01f);
                        if(++delayHead==int(delayLine.size()))delayHead=0;
                        if(delayCount<int(delayLine.size()))++delayCount;
                    }
                    break;
                }
                case Limit: {
                    float top=linear(v),recover=1-std::exp(-1.35f/(48*c.limitRelease));
                    for(auto& x:b) {
                        lim=std::min(lim+(1-lim)*recover,top/std::max(1.e-7f,std::abs(x)));
                        x=std::clamp(x*lim,-top,top);
                    }
                    break;
                }
                default:break;
            }
    }
};
class Engine {
    Kernel primary;
    std::array<std::unique_ptr<Kernel>,Builtins-KindCount> extra{};
    std::array<Config,Builtins-KindCount> isolated{};
    std::array<unsigned,Builtins-KindCount> generations{};
    std::array<int,Builtins-KindCount> kinds{-1,-1,-1};
public:
    Engine(){for(auto& p:extra)p=std::make_unique<Kernel>(false);}
    template<typename Host>
    void run(const Config& c,Block& b,Host&& vst) noexcept {
        for(auto& x:b)x=sane(x);
        primary.prepare(c);
        for(int i=KindCount;i<Builtins;++i){
            const int slot=i-KindCount;auto& one=isolated[slot];int k=c.kind(i);
            if(k!=kinds[slot]||c.generation[slot]!=generations[slot]){extra[slot]->reset();kinds[slot]=k;generations[slot]=c.generation[slot];}
            one=c;one.applyAdvanced(c.duplicateAdvanced[slot]);one.count=0;
            if(k>=0&&k<KindCount&&c.active(i)){one.count=1;one.order[0]=k;one.value[k]=c.value[i];one.enabled[k]=true;one.eq3Gain[0]=c.eq3Gain[c.eq3Slot(i)];}
            extra[i-KindCount]->prepare(one);
        }
        if(!c.bypass)for(int n=0;n<c.count;++n){
            const int id=c.order[n];if(!c.enabled[id])continue;
            if(id<KindCount)primary.process(id,c.value[id],c,b);
            else if(id<Builtins){int k=c.kind(id);if(k>=0&&k<KindCount)extra[id-KindCount]->process(k,c.value[id],isolated[id-KindCount],b);}
            else vst(id-Builtins,b);
            for(auto& x:b)x=sane(x);
        }
        for(auto& x:b)x=std::clamp(x,-1.f,1.f);
    }
    void run(const Config& c,Block& b) noexcept {run(c,b,[](int,Block&){});}
};
}
