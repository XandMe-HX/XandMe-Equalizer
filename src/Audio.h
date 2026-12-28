#pragma once
#include "Plugins.h"
#include "Pipe.h"
#include "MonitorClock.h"
#include <chrono>
#include <thread>
#include "DirectMicWin.h"
namespace juce { String xandmeWasapiEndpoint(AudioIODeviceType*,const String&,bool,bool); }
namespace xm {
struct Clip {
    enum State{Idle,Begin,Recording,End,Ready,PlayA,PlayB};
    static constexpr int capacity=1000;
    std::vector<Block> raw=std::vector<Block>(capacity),wet=std::vector<Block>(capacity);
    std::atomic<int> state{Idle},length{0};
    void record() {
        int prev=state.load();
        if(prev==Idle||prev==Ready)state.compare_exchange_strong(prev,Begin);
        else if(prev==Recording)state.compare_exchange_strong(prev,End);
        else if(prev==Begin)state.compare_exchange_strong(prev,length>0?Ready:Idle);
    }
    bool requestPlayback(int mode) noexcept {
        if(mode!=PlayA&&mode!=PlayB)return false;
        int current=state.load();
        if(current!=Ready&&current!=PlayA&&current!=PlayB)return false;
        return state.compare_exchange_strong(current,current==mode?Ready:mode);
    }
    void capture(const Block& a,const Block& b) noexcept {
        int s=state.load();
        if(s==Begin){
            if(!state.compare_exchange_strong(s,Recording))return;
            length=0;s=Recording;
        }
        if(s==Recording){
            int n=length.load();if(n<0||n>=capacity){state=Ready;return;}raw[n]=a;wet[n]=b;length=++n;
            if(n==capacity)state=Ready;
        } else if(s==End)state=Ready;
    }
};
struct Listener final : AudioIODeviceCallback {
    Clip& clip;
    Pipe<Block,12> fifo;
    std::atomic<bool> enabled{false},rawMonitor{false},error{false};
    std::atomic<float> volume{.20f};
    Block current{};
    int offset=N,played=0,frameSize=N,renderSize=N,clickLeft=0;
    MonitorClock clock;
    std::atomic<unsigned> starved{0},overflow{0},discarded{0};
    std::atomic<bool> tick{false},flush{false};
    bool primed=false;
    explicit Listener(Clip& c):clip(c){}
    void reset(){
        fifo.clear();tick=false;flush=false;clickLeft=0;frameSize=renderSize=N;clock.reset();starved=overflow=discarded=0;current.fill(0);offset=N;played=0;primed=false;error=false;
        if(clip.state>=Clip::PlayA)clip.state=Clip::Ready;
    }
    void audioDeviceAboutToStart(AudioIODevice* dev) override {
        frameSize=dev&&dev->getCurrentSampleRate()==44100.?441:N;
        renderSize=frameSize;offset=renderSize;clock.reset();played=0;primed=false;clickLeft=0;flush=true;
    }
    void audioDeviceStopped() override {error=true;}
    void audioDeviceError(const String&) override {error=true;}
    void audioDeviceIOCallbackWithContext(const float*const*,int,float*const* out,int num,int samples,
                                         const AudioIODeviceCallbackContext&) override {
        if(flush.exchange(false)){
            // Only the consumer discards queued blocks while capture is running.
            for(int n=0;n<12&&fifo.pop(current);++n){}
            current.fill(0);renderSize=frameSize;offset=renderSize;clock.reset();primed=false;clickLeft=0;played=0;
        }
        if(tick.exchange(false)&&enabled.load())clickLeft=168;
        const float mix=std::clamp(volume.load(std::memory_order_relaxed),0.f,1.f);
        for(int i=0;i<samples;++i){
            if(offset>=renderSize){
                int mode=clip.state.load();
                if(mode==Clip::PlayA||mode==Clip::PlayB){
                    if(played<clip.length) {
                        current=(mode==Clip::PlayA?clip.raw:clip.wet)[played++];
                    } else {current.fill(0);played=0;clip.state.compare_exchange_strong(mode,Clip::Ready);}
                    primed=false;renderSize=frameSize;clock.reset();
                }else{
                    played=0;
                    if(!primed&&fifo.available()>=2)primed=true;
                    // Only severe backlog needs a hard drop; ordinary clock drift is compensated by a small resampling ratio.
                    if(primed&&fifo.available()>9){fifo.pop(current);++discarded;}
                    if(!primed||!fifo.pop(current)){
                        if(primed&&enabled)++starved;
                        current.fill(0);primed=false;clock.reset();renderSize=frameSize;
                    }else renderSize=clock.length(frameSize,fifo.available());
                    if(!enabled)current.fill(0);
                }
                offset=0;
            }
            float x=float(offset++)*N/renderSize;
            int j=std::min(int(x),N-1);
            float value=current[j]+(current[std::min(j+1,N-1)]-current[j])*(x-j);
            if(clip.state!=Clip::PlayA&&clip.state!=Clip::PlayB&&!enabled.load(std::memory_order_relaxed)){
                // Mute the current partial live block immediately, not only at
                // the next FIFO read. A/B still works with live listening off.
                value=0;clickLeft=0;
            }
            if(clickLeft>0){
                value+=.055f*(clickLeft/168.f)*std::sin(.19f*clickLeft);
                --clickLeft;
            }
            const float s=std::clamp(value*mix,-1.f,1.f);
            for(int ch=0;ch<num;++ch)if(out&&out[ch])out[ch][i]=s;
        }
    }
};
inline bool cableName(const String& s) {
    return s.containsIgnoreCase("CABLE") && (s.containsIgnoreCase("Input")||s.containsIgnoreCase("VB-Audio"));
}
// Never send live monitoring to a known virtual loopback/mixer endpoint.
inline bool monitorName(const String& name){
    if(name.trim().isEmpty())return false;
    for(const char* s:{"cable","voicemeeter","loopback","stereo mix","virtual output","stream mix"})
        if(name.containsIgnoreCase(s))return false;
    return true;
}
// A recording endpoint may still expose a desktop mix. Never select a
// virtual cable, loopback or render mix as a microphone, even from a saved session.
inline bool microphoneName(const String& name) {
    auto s=name.trim().toLowerCase();
    for(const char* banned:{"cable","stereo mix","stereo-mix","stereomix","what u hear","wave out",
        "loopback","desktop audio","monitor of","speaker","voicemeeter","virtual output",
        "rekam pemutaran","campuran stereo","mixagem","sndvol","stream mix","output capture"})
        if(s.contains(banned))return false;
    return s.contains("mic")||s.contains("mikrofon")||s.contains("headset")||s.contains("headphone input");
}
// One 10 ms block at each rate. Keep interpolation history and the trailing
// source sample across blocks. The interpolator's first downsample consumes 479.
struct RateBridge {
    WindowedSincInterpolator filter;
    std::array<float,N+4> source{};
    int carry=0;
    void reset() noexcept {filter.reset();carry=0;}
    bool convert(const Block& input,int from,Block& output,int to) noexcept {
        if(carry<0||carry>4||from<1||from>N||to<1||to>N)return false;
        std::copy_n(input.begin(),from,source.begin()+carry);
        const int available=from+carry;
        const int used=filter.process(double(from)/to,source.data(),output.data(),to,available,0);
        carry=available-used;
        if(carry<0||carry>4)return false;
        for(int i=0;i<carry;++i)source[i]=source[used+i];
        return true;
    }
};
struct Stream final : AudioIODeviceCallback {
    Rack rack;
    std::unique_ptr<AudioIODeviceType> type{AudioIODeviceType::createAudioIODeviceType_WASAPI(WASAPIDeviceMode::shared)};
    std::unique_ptr<AudioIODevice> io,monitor;
    std::unique_ptr<Engine> dsp;
    Clip clip;
    Listener listen{clip};
    Pipe<Config,16> commands;
    Pipe<Block,24> scope;
    Config cfg;
    std::atomic<float> input{0},output{0};
    std::atomic<unsigned> blocks{0},late{0},gaps{0};
    std::chrono::steady_clock::time_point lastCallback{};
    std::atomic<bool> bad{false},visible{true};
    int fill=0,period=N;
    bool carryMode=false;
    RateBridge toEngine,fromEngine;
    Block nativeInput{},nativeOutput{};
    Block raw{},result{};
    String mic,cable,headphones,micEndpoint;
    bool directMode=false;
    direct::Mapping directMap;
    std::atomic<bool> directRun{false},directReady{false};
    std::thread directWorker;
    void runDirect() noexcept {
        ScopedNoDenormals guard;
        uint32_t previousGeneration=0;
        while(directRun.load(std::memory_order_acquire)){
            for(int i=0;i<4;++i){
                int n=directMap.pump.pull(nativeInput,direct::tick());
                if(!n)break;
                if(previousGeneration!=directMap.pump.generation){toEngine.reset();previousGeneration=directMap.pump.generation;}
                if(n==N)raw=nativeInput;
                else if(!toEngine.convert(nativeInput,n,raw,N)){directMap.pump.disable();bad=true;break;}
                process();
                if(!directMap.pump.push(result,direct::tick()))break;
            }
            directReady.store(directMap.pump.ready,std::memory_order_release);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }
    static_assert(std::atomic<float>::is_always_lock_free);
    ~Stream() override {stop();}
    static void closeDevice(std::unique_ptr<AudioIODevice>& dev) {
        if(dev){dev->stop();dev->close();dev.reset();}
    }
    void stop(){
        directRun=false;if(directWorker.joinable())directWorker.join();directReady=false;directMap.close();
        listen.enabled=false;closeDevice(io);closeDevice(monitor);listen.reset();
        if(clip.state!=Clip::Idle) clip.state=clip.length>0?Clip::Ready:Clip::Idle;
        commands.clear();scope.clear();input=0;output=0;bad=false;
        raw.fill(0);result.fill(0);fill=0;carryMode=false;dsp.reset();lastCallback={};
        for(auto& slot:rack.slots)slot.suspend();
        nativeInput.fill(0);nativeOutput.fill(0);period=N;toEngine.reset();fromEngine.reset();
    }
    String start(const Config& c) {
        stop();cfg=c;
        if(!type||mic.isEmpty())return uiText("Pilih mikrofon aktif","Select an active microphone");
        if(!microphoneName(mic))return uiText("Pilih mikrofon fisik agar tidak terjadi umpan balik","Select a physical mic to prevent feedback");
        if(cable.isNotEmpty()&&!cableName(cable))return uiText("Pilih CABLE Input","Select CABLE Input");
        if(cable.isNotEmpty()){
            auto outputs=type->getDeviceNames(false);int normal=type->getDefaultDeviceIndex(false);
            if(normal>=0&&normal<outputs.size()&&outputs[normal]==cable)
                return uiText("Kabel juga menerima audio Windows. Pilih speaker sebagai output Windows.","The cable also receives Windows audio. Choose speakers for Windows playback.");
        }
        if(directMode){
            if(cable.isNotEmpty())return uiText("Pilih satu jalur audio.","Choose one audio route.");
            auto guid=micEndpoint.substring(micEndpoint.lastIndexOfChar('{'));
            if(guid.length()!=38||!guid.startsWithChar('{')||!guid.endsWithChar('}')||!guid.containsOnly("{}0123456789abcdefABCDEF-"))
                return uiText("ID mikrofon tidak valid untuk APO.","Invalid microphone endpoint ID for APO.");
            auto ringFile=File::getSpecialLocation(File::commonApplicationDataDirectory).getChildFile("XandMeEqualizer/MicPlugin/ring2.bin");
            if(!directMap.open(ringFile.getFullPathName().toWideCharPointer(),direct::micHash(guid.toWideCharPointer())))
                return uiText("Direct Mic belum dipasang atau sedang dipakai. Pilih Tes lokal.","Direct Mic is not provisioned or is busy. Choose Local test.");
        }
        io.reset(type->createDevice(cable,mic));
        if(!io){stop();return uiText("Perangkat terputus. Menunggu sambungan","Device disconnected. Waiting for reconnection");}
        BigInteger chan,outputs;chan.setBit(0);
        if(cable.isNotEmpty()){outputs.setBit(0);outputs.setBit(1);}
        // Shared-mode callbacks follow the system mix period. Avoid asking for
        // 48 kHz data in a queue sized for a 44.1 kHz microphone.
        auto error=io->open(chan,outputs,0.0,N);
        if(error.isNotEmpty()||(io->getCurrentSampleRate()!=44100.&&io->getCurrentSampleRate()!=rate)){
            io->close();
            error=io->open(chan,outputs,rate,N);
        }
        if(error.isNotEmpty()||(io->getCurrentSampleRate()!=44100.&&io->getCurrentSampleRate()!=rate)){
            stop();return uiText("WASAPI gagal. Cek izin mikrofon dan format 48 kHz. ","WASAPI failed. Check mic permissions and 48 kHz format. ")+error;
        }
        period=int(io->getCurrentSampleRate()/100);
        // Touch the model's code and weights before the first real-time callback.
        // Discard the whole temporary state so no calibration signal reaches the user.
        try {
        if(c.active(Denoise)&&c.value[Denoise]>0){
            Engine warm;Config noiseOnly;noiseOnly.enabled.fill(false);noiseOnly.enabled[Denoise]=true;
            Block samples{};
            for(int i=0;i<N;++i)samples[i]=float(.1*std::sin(2*pi*i/240));
            warm.run(noiseOnly,samples);
        }
        dsp=std::make_unique<Engine>();
        } catch(const std::exception&) {
            stop();return uiText("Inisialisasi DSP gagal. Audio tidak dijalankan.","DSP initialization failed. Audio was not started.");
        }
        io->start(this);
        if(!io->isPlaying()){stop();return uiText("Mikrofon gagal dimulai","Could not start microphone");}
        if(directMode){
            try{directRun=true;directWorker=std::thread([this]{runDirect();});}
            catch(...){stop();return uiText("Worker Direct Mic gagal dimulai.","Direct Mic worker could not start.");}
        }
        return {};
    }
    String openMonitor() {
        if(!type||!monitorName(headphones)||headphones==cable)return uiText("Pilih headphone untuk mendengar tes","Select headphones to hear the test");
        if(monitor&&monitor->isPlaying()&&monitor->getName()==headphones
           &&type->getIndexOfDevice(monitor.get(),false)==type->getDeviceNames(false).indexOf(headphones))return {};
        closeDevice(monitor);
        monitor.reset(type->createDevice(headphones,{}));
        if(!monitor)return uiText("Perangkat monitor tidak ada","Monitor device unavailable");
        BigInteger channels;channels.setBit(0);if(monitor->getOutputChannelNames().size()>1)channels.setBit(1);
        auto err=monitor->open({},channels,0.,N);
        if(err.isNotEmpty()||(monitor->getCurrentSampleRate()!=44100.&&monitor->getCurrentSampleRate()!=rate)){monitor->close();err=monitor->open({},channels,rate,N);}
        if(err.isNotEmpty()||(monitor->getCurrentSampleRate()!=44100.&&monitor->getCurrentSampleRate()!=rate)){
            closeDevice(monitor);return uiText("Cek headphone 44,1/48 kHz. ","Check headphone 44.1/48 kHz support. ")+err;
        }
        listen.error=false;monitor->start(&listen);
        if(!monitor->isPlaying()){closeDevice(monitor);return uiText("Monitor tidak bisa diputar","Cannot start monitor");}
        return {};
    }
    void audioDeviceAboutToStart(AudioIODevice*)override{}
    void audioDeviceStopped()override{bad=true;}
    void audioDeviceError(const String&)override{bad=true;}
    void process() noexcept {
        const auto start=std::chrono::steady_clock::now();
        for(int n=0;n<15&&commands.pop(cfg);++n){}
        result=raw;
        for(int i=0;i<plugins;++i)if(!cfg.active(Builtins+i))rack.slots[i].suspend();
        dsp->run(cfg,result,[this](int slot,Block& b){rack.run(slot,b);});
        clip.capture(raw,result);
        if(listen.enabled.load()&&clip.state<Clip::PlayA&&!listen.fifo.push(listen.rawMonitor.load()?raw:result))++listen.overflow;
        if(visible.load(std::memory_order_relaxed)){
            scope.push(result);
            float a=0,b=0;
            for(int i=0;i<N;++i) {a=std::max(a,std::abs(raw[i]));b=std::max(b,std::abs(result[i]));}
            input=std::max(a,input.load()*.96f);output=std::max(b,output.load()*.96f);
        }
        ++blocks;
        if(std::chrono::steady_clock::now()-start>=std::chrono::milliseconds(10))++late;
    }
    void audioDeviceIOCallbackWithContext(const float*const* in,int inputs,float*const* out,int outputs,
                 int frames,const AudioIODeviceCallbackContext&) override {
        // Keep the selected capture stream alive, but never feed its post-APO
        // samples back into the direct microphone. The separate worker owns DSP.
        if(directMode){for(int ch=0;ch<outputs;++ch)if(out&&out[ch])std::fill_n(out[ch],frames,0.f);return;}
        ScopedNoDenormals guard;
        const auto now=std::chrono::steady_clock::now();
        if(lastCallback.time_since_epoch().count() && now-lastCallback>std::chrono::milliseconds(30))++gaps;
        lastCallback=now;
        if(period==441){
            for(int i=0;i<frames;++i){
                nativeInput[fill]=inputs&&in&&in[0]?sane(in[0][i]):0.f;
                for(int ch=0;ch<outputs;++ch)if(out&&out[ch])out[ch][i]=nativeOutput[fill];
                if(++fill==period){
                    fill=0;
                    if(!toEngine.convert(nativeInput,period,raw,N)){bad=true;raw.fill(0);}
                    process();
                    if(outputs&&!fromEngine.convert(result,N,nativeOutput,period)){bad=true;nativeOutput.fill(0);}
                    for(int j=0;j<period&&outputs;++j)nativeOutput[j]=std::clamp(nativeOutput[j],-1.f,1.f);
                }
            }
            return;
        }
        // Fast path for 10 ms WASAPI periods. Other sizes carry one block across calls.
        if(frames%N)carryMode=true;
        if(!carryMode){
            for(int off=0;off<frames;off+=N){
                for(int i=0;i<N;++i)raw[i]=inputs&&in&&in[0]?sane(in[0][off+i]):0.f;
                process();
                for(int ch=0;ch<outputs;++ch)if(out&&out[ch])std::copy_n(result.data(),N,out[ch]+off);
            }
        } else {
            for(int i=0;i<frames;++i) {
                raw[fill]=inputs&&in&&in[0]?sane(in[0][i]):0.f;
                for(int ch=0;ch<outputs;++ch)if(out&&out[ch])out[ch][i]=result[fill];
                if(++fill==N){process();fill=0;}
            }
        }
    }
};
}
