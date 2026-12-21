#pragma once
#include "Panel.h"
#include <thread>

namespace xm {
inline int visualCheck(File path) {
    if(!stateChecks())return 30;
    if(!logo().isValid())return 31;
    if(!path.createDirectory().wasOk())return 32;
    auto p=std::make_unique<Panel>(true);
    auto& ui=*p;
    for(int w:{1366,1920})for(int percent:{100,125,150}){
        int h=w==1366?768:1080;
        const float scale=percent/100.f;
        ui.setSize(int(w/scale),int(h/scale)-80); // reserve logical space for the taskbar and title
        if(ui.filters.getBottom()>ui.status.getY()||ui.meters.getY()<ui.status.getBottom()
            ||ui.plot.getBottom()>ui.db.getY()||ui.plot.getWidth()<400||ui.filters.getHeight()%38!=0||ui.filters.getHeight()<38
            ||ui.undo.getX()<ui.split()+170||ui.hz.getWidth()<110)return 33;
        auto target=path.getChildFile(String(w)+"x"+String(h)+"-"+String(percent)+".png");
        auto image=ui.createComponentSnapshot(ui.getLocalBounds(),true,scale);
        FileOutputStream out(target);out.setPosition(0);out.truncate();
        if(!out.openedOk()||!PNGImageFormat().writeImageToStream(image,out))return 34;
        out.flush();
    }
    ui.toggle();if(!ui.cfg.bypass)return 35;
    ui.undoLast();if(ui.cfg.bypass)return 36;
    ui.list.shift(Eq,-1);if(ui.cfg.index(Eq)!=Eq-1)return 37;
    ui.removeFilter(Eq);if(ui.cfg.index(Eq)>=0)return 38;
    ui.undoLast();if(ui.cfg.index(Eq)<0)return 39;
    auto& a=ui.audio;a.dsp=std::make_unique<Engine>();a.cfg=Config{};a.cfg.bypass=true;
    a.clip.record();a.raw.fill(.123f);a.process();a.clip.record();a.process();
    if(a.clip.state!=Clip::Ready||a.clip.length!=1||a.clip.raw[0]!=a.clip.wet[0])return 40;
    a.visible=false;a.scope.clear();a.process();if(a.scope.available()!=0)return 41;
    // The A/B path only feeds the headphone stream.
    std::array<float,N> monitorL{},monitorR{};
    float* monitorOut[]{monitorL.data(),monitorR.data()};
    for(auto mode:{Clip::PlayA,Clip::PlayB}){
        a.clip.state=mode;
        a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,N,{});
        if(std::abs(monitorL[100]-.123f*.35f)>1.e-6f||monitorR[200]!=monitorL[200])return 44;
        a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,N,{});
        if(a.clip.state!=Clip::Ready||monitorL[0]!=0)return 45;
    }
    // Exercise carryover when the WASAPI block is not a multiple of 480.
    std::array<float,128> chunk{},bypass{};
    const float* micIn[]{chunk.data()};
    float* sink[]{bypass.data()};
    a.result.fill(0);
    for(int block=0;block<20;++block){
        for(int i=0;i<128;++i)chunk[i]=(block*128+i+1)/4096.f;
        a.audioDeviceIOCallbackWithContext(micIn,1,sink,1,128,{});
        for(int i=0;i<128;++i)if(bypass[i]!=std::max(0,block*128+i+1-N)/4096.f)return 46;
    }
    if(a.clip.state!=Clip::Ready||a.scope.available()!=0)return 47;
    // Measure only sample delay through the internal DSP with all effects enabled.
    a.cfg.bypass=false;a.cfg.enabled.fill(true);
    // RNNoise suppresses stationary broadband noise. Excite it with gliding voiced harmonics.
    // Measure the fully wet chain and its aligned parallel path independently, after warm-up.
    String results="Session, undo, bypass, ordering, A/B, headphone playback, 128-frame carry, hidden rendering, geometry OK\n";
    bool ok=true;
    for(float mix:{100.f,50.f}){
        a.cfg.value[Denoise]=mix;
        a.dsp=std::make_unique<Engine>();
        std::vector<float> before(N*90),after(N*90);
        double phase=0;
        for(int frame=0;frame<90;++frame){
            for(int i=0;i<N;++i){
                const int n=frame*N+i;
                double t=double(n)/rate;
                phase+=2*pi*(167+78*t+27*std::sin(31*t)+8*std::sin(72*t))/rate;
                double v=0;
                for(int k=1;k<=15;++k)v+=std::sin(k*phase+.1*k*k)/(k+2);
                before[n]=a.raw[i]=float(v*(.30+.08*std::sin(53*t)));
            }
            a.process();std::copy(a.result.begin(),a.result.end(),after.begin()+N*frame);
        }
        double best=0;int lag=-1;
        for(int offset=0;offset<4800;++offset){
            double corr=0,u=0,v=0;
            for(int i=N*28;i<N*78;i+=3){
                double x=before[i],y=after[i+offset];
                corr+=x*y;u+=x*x;v+=y*y;
            }
            double confidence=std::abs(corr)/std::sqrt(u*v+1.e-18);
            if(confidence>best){best=confidence;lag=offset;}
        }
        results+="DSP only: RNNoise="+String(int(mix))+"% lag samples="+String(lag)+" ms="+String(lag/48.,3)+" correlation="+String(best,4)+"\n";
        ok=ok&&lag>=0&&lag<2400&&best>=.20;
    }
    if(!path.getChildFile("results.txt").replaceWithText(results))return 43;
    return ok?0:42;
}

// Explicit local diagnostic. The microphone is used only in --measure-realtek mode.
// The window remains visible. No WAV, monitoring, virtual sink or user session is opened.
struct Measurement final : DocumentWindow, private juce::Timer {
    Panel ui{true};
    File report;
    bool live=false;
    int seconds=0,step=0;
    double start=0,cpuStart=0,peak=0;
    Measurement(File folder,bool useMic,int duration)
        : DocumentWindow("XandMe Equalizer",colour::base,closeButton),
          report(folder.getChildFile("measurement.txt")),live(useMic),seconds(duration) {
        setUsingNativeTitleBar(true);setContentNonOwned(&ui,false);
        auto area=Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
        centreWithSize(std::max(800,std::min(1120,area.getWidth()-24)),std::max(398,std::min(690,area.getHeight()-54)));
        ui.setInterceptsMouseClicks(true,false);
    }
    ~Measurement() override {juce::Timer::stopTimer();ui.audio.stop();clearContentComponent();}
    void closeButtonPressed() override {finish(51);}
    void finish(int code){
        juce::Timer::stopTimer();ui.audio.stop();JUCEApplication::getInstance()->setApplicationReturnValue(code);JUCEApplication::quit();
    }
    void begin(){
        if(!report.getParentDirectory().createDirectory().wasOk()||report.exists()){finish(52);return;}
        auto& a=ui.audio;
        ui.cfg=preset(2);ui.cfg.enabled.fill(true);ui.refresh();
        const String label=live?"Tes mikrofon Realtek tanpa rekaman":"Tes sintetis tanpa mikrofon";
        setName(label);ui.say(label+" | Tutup untuk berhenti");
        setVisible(true);
        if(live){
            if(!a.type){finish(53);return;}
            a.type->scanForDevices();
            for(auto name:a.type->getDeviceNames(true))
                if(name.containsIgnoreCase("Realtek")&&name.containsIgnoreCase("Mic")){a.mic=name;break;}
            if(a.mic.isEmpty()){report.replaceWithText("No Realtek microphone");finish(54);return;}
            ui.left.mic.addItem(a.mic,1);ui.left.mic.setSelectedId(1,dontSendNotification);
            auto err=a.start(ui.cfg);if(err.isNotEmpty()){report.replaceWithText(err);finish(55);return;}
        }else{a.dsp=std::make_unique<Engine>();a.cfg=ui.cfg;}
        start=Time::getMillisecondCounterHiRes();cpuStart=processCPU();
        juce::Timer::startTimer(10);
    }
    void timerCallback()override{
        auto& a=ui.audio;
        const double elapsed=(Time::getMillisecondCounterHiRes()-start)*.001;
        if(!live){
            for(int k=0;k<30&&a.blocks.load()<unsigned(elapsed*100);++k){
                int base=int(a.blocks.load())*N;
                for(int i=0;i<N;++i)a.raw[i]=float(.18*std::sin((i+base)*.03)+.07*std::sin((i+base)*.08));
                a.process();
            }
        }
        if(elapsed*20>=step){
            ++step;ui.timerCallback();peak=std::max(peak,memoryMB());
            if(step%20==0||elapsed>=seconds){
                double cpu=100*(processCPU()-cpuStart)/(elapsed*std::max(1,SystemStats::getNumCpus()));
                auto xrun=a.io?a.io->getXRunCount():-1;
                String summary=String(live?"Realtek input only":"Synthetic input")+" elapsed_s="+String(elapsed,3)
                    +" cpu_pct="+String(cpu,3)+" peak_working_set_MB="+String(peak,2)
                    +" blocks="+String((int)a.blocks.load())+" late="+String((int)a.late.load())
                    +" xruns="+String(xrun)+" input_latency_samples="+String(a.io?a.io->getInputLatencyInSamples():0)
                    +" periods_over_30ms="+String((int)a.gaps.load())+" device_error="+String(int(a.bad.load()))+"\n";
                ui.say(String(live?"Tes mic lokal":"Simulasi")+"   "+String(int(elapsed))+" / "+String(seconds)+" dtk     CPU "+String(cpu,2)+"%     RAM "+String(peak,1)+" MB");
                if(!report.replaceWithText(summary)){finish(56);return;}
                if(elapsed>=seconds||a.bad){finish(a.bad||a.blocks.load()<unsigned(seconds*98)?57:0);return;}
            }
        }
    }
};
}
