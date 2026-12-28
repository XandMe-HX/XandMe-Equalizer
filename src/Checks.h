#pragma once
#include "Panel.h"
#include <thread>

namespace xm {
inline int visualCheck(File path) {
    if(!stateChecks())return 30;
    if(MotionCurve::ease(-1,190)!=0||MotionCurve::ease(190,190)!=1||MotionCurve::alpha(0,42)>.83f||MotionCurve::alpha(244,84)<.999f||MotionCurve::magnet(-100,40)!=-2.f||MotionCurve::magnet(100,40)!=2.f||MotionCurve::magnet(10,0)!=0)return 93;
    if(!logo().isValid()||!trayLogo().isValid()||logo().getPixelAt(0,0).getAlpha()!=0||trayLogo().getPixelAt(0,0).getAlpha()!=0)return 31;
    if(!microphoneName("Microphone (Realtek(R) Audio)")||!microphoneName("Headset Microphone")
       ||microphoneName("Stereo Mix (Realtek)")||microphoneName("CABLE Output (Microphone)")
       ||microphoneName("Desktop Audio")||microphoneName("Microphone Loopback")||microphoneName("Speakers"))return 63;
    if(!obsChecks()||!monitorName("Headphones (Realtek)")||monitorName("CABLE Output")||monitorName("VoiceMeeter Input"))return 64;
    if(!path.createDirectory().wasOk())return 32;
    {
        englishUI=true;
        auto english=std::make_unique<Panel>(true);
        english->setSize(910,432);
        if(english->left.monitor.getButtonText()!="Listen"||english->more.getButtonText()!="Settings"||
            english->list.rows[Comp].on.getButtonText()!="Compressor"||english->left.presets.getItemText(8)!="Singing")return 77;
        english->setRawMonitor(true);
        if(english->left.source.getButtonText()!="Raw")return 78;
        english->session.motion=2;english->motionChanged();
        if(english->sidebar.animate||english->filters.animate||english->sidebar.getAlpha()!=1.f||english->filters.getAlpha()!=1.f||english->start.getAlpha()!=1.f)return 79;
        if(!english->createComponentSnapshot(english->getLocalBounds()).isValid())return 80;
        englishUI=false;
    }
    auto p=std::make_unique<Panel>(true);
    auto& ui=*p;
    // Verify the exact name/ID bridge on whatever active endpoints the runner exposes.
    // No hardware endpoint is opened, and an empty runner list is not a hotplug pass.
    if(juce::xandmeWasapiEndpoint(nullptr,"missing",true,false).isNotEmpty())return 85;
    int enumeratedEndpoints=0;
    if(ui.audio.type){
        ui.audio.type->scanForDevices();
        for(bool input:{true,false})for(auto name:ui.audio.type->getDeviceNames(input)){
            auto id=ui.endpointId(name,input);
            if(id.isEmpty()||ui.endpointName(id,input)!=name)return 86;
            ++enumeratedEndpoints;
        }
    }
    const auto folder=File::getSpecialLocation(File::tempDirectory).getChildFile("XandMe-preset-"+Uuid().toString());
    if(!folder.createDirectory().wasOk())return 87;
    auto saved=folder.getChildFile("Fixture.xmeq");
    Session custom;custom.cfg=preset(4);
    const bool wrote=custom.save(saved,false);
    ui.reloadPresets(saved,folder);
    const bool listed=ui.left.presets.getSelectedId()==100&&ui.left.presets.getItemText(presetCount)=="Fixture";
    const bool read=wrote&&ui.loadPreset(saved,100)&&ui.cfg.value[TrimGain]==9.f;
    saved.deleteFile();folder.deleteFile();ui.reloadPresets({},folder);
    if(!wrote||!listed||!read)return 88;
    // Drop fixture history so the rest of the test starts from the original preset.
    ui.history.clear();ui.redoStack.clear();ui.cfg=preset(4);ui.refresh();
    for(bool light:{true,false})for(int w:{1366,1920})for(int percent:{100,125,150}){
        ui.setTheme(light);
        int h=w==1366?768:1080;
        const float scale=percent/100.f;
        ui.setSize(int(w/scale),int(h/scale)-80); // reserve logical space for the taskbar and title
        if(ui.start.getBounds().getCentreX()!=ui.getWidth()/2||ui.start.getY()<ui.meters.getY()||ui.filters.getBottom()>ui.status.getY()||ui.meters.getY()<ui.status.getBottom()
            ||ui.plot.getBottom()>ui.db.getY()||ui.plot.getWidth()<400||ui.filters.getHeight()%38!=0||ui.filters.getHeight()<38
            ||ui.undo.getX()<ui.split()+170||ui.hz.getWidth()<110||ui.obs.getX()<ui.split()+180
            ||ui.obs.getRight()>ui.add.getX()||ui.mode.getRight()>ui.getWidth()||ui.plot.getHeight()<105)return 33;
        if(ui.left.monitor.getBottom()>ui.sidebar.getHeight()||ui.left.volume.getBottom()>ui.sidebar.getHeight())return 72;
        for(int n=0;n<ui.left.getNumChildComponents();++n){
            auto* c=ui.left.getChildComponent(n);
            if(c->getY()<ui.sidebar.getHeight()&&c->getBottom()>ui.sidebar.getHeight())return 73;
        }
        auto target=path.getChildFile(String(w)+"x"+String(h)+"-"+String(percent)+(light?"-light.png":"-dark.png"));
        auto image=ui.createComponentSnapshot(ui.getLocalBounds(),true,scale);
        FileOutputStream out(target);out.setPosition(0);out.truncate();
        if(!out.openedOk()||!PNGImageFormat().writeImageToStream(image,out))return 34;
        out.flush();
    }
    // Settings surfaces must fit at the smallest supported logical size.
    ui.setSize(910,432);ui.settings();
    auto& prefs=static_cast<Panel::SettingsSurface&>(*ui.settingsOverlay);
    for(int tab=0;tab<6;++tab){
        auto* theme=dynamic_cast<Theme*>(&ui.getLookAndFeel());const int icon=Theme::settingsIcon(prefs.tabs[tab].getComponentID());
        if(!theme||icon<0||!theme->glyphs.shapes[icon]||!theme->invertedGlyphs.shapes[icon])return 92;
    }
    for(bool light:{true,false})for(int page=0;page<6;++page){
        ui.setTheme(light);prefs.showPage(page);
        for(auto* c:prefs.fields)if(!prefs.getLocalBounds().contains(c->getBounds()))return 90;
        auto target=path.getChildFile("settings-"+String(page)+(light?"-light.png":"-dark.png"));
        auto img=prefs.createComponentSnapshot(prefs.getLocalBounds(),true,1.5f);
        FileOutputStream out(target);out.setPosition(0);out.truncate();
        if(!out.openedOk()||!PNGImageFormat().writeImageToStream(img,out))return 91;
    }
    prefs.setVisible(false);
    // Invalidate the cached response after a band change, a drag and a theme switch.
    auto inspect=[&]{
        auto img=ui.plot.createComponentSnapshot(ui.plot.getLocalBounds(),true,1.f);
        return img.isValid()&&ui.plot.cachedBand==ui.plot.band&&ui.plot.cachedBase==colour::base;
    };
    ui.plot.band=4;if(!inspect())return 65;
    ui.plot.rebuild();if(ui.plot.cachedBand!=-1||!inspect())return 66;
    ui.setTheme(true);if(!inspect())return 67;
    ui.setTheme(false);if(!inspect())return 68;
    ui.plot.band=5;
    ui.toggle();if(!ui.cfg.bypass)return 35;
    ui.undoLast();if(ui.cfg.bypass)return 36;
    ui.undoLast(true);if(!ui.cfg.bypass)return 74;
    ui.undoLast();if(ui.cfg.bypass)return 75;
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
        if(std::abs(monitorL[100]-.123f*.20f)>1.e-6f||monitorR[200]!=monitorL[200])return 44;
        a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,N,{});
        if(a.clip.state!=Clip::Ready||monitorL[0]!=0)return 45;
    }
    a.listen.reset();a.clip.wet[0].fill(.25f);
    if(!a.clip.requestPlayback(Clip::PlayA))return 111;
    a.listen.flush=true;a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,64,{});
    if(std::abs(monitorL[63]-.123f*.20f)>1.e-6f)return 112;
    if(!a.clip.requestPlayback(Clip::PlayB))return 113;
    a.listen.flush=true;a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,64,{});
    if(std::abs(monitorL[63]-.25f*.20f)>1.e-6f)return 114;
    if(!a.clip.requestPlayback(Clip::PlayB))return 115;
    a.listen.flush=true;a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,64,{});
    if(monitorL[63]!=0||a.clip.state!=Clip::Ready)return 116;
    // Start the independent FIFO test on a fresh block, not the partial silence left by A/B stop.
    a.listen.reset();a.listen.enabled=true;a.listen.volume=.16f;
    if(!a.listen.fifo.push(a.raw)||!a.listen.fifo.push(a.raw))return 70;
    a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,N,{});
    if(std::abs(monitorL[111]-.123f*.16f)>1.e-6f||monitorL[111]!=monitorR[111])return 71;
    // Mute and full-volume bounds, including in the middle of a block.
    a.listen.reset();a.listen.enabled=true;a.listen.volume=1.f;
    Block loud{};loud.fill(.90f);
    a.listen.fifo.push(loud);a.listen.fifo.push(loud);
    a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,64,{});
    if(std::abs(monitorL[63]-.9f)>1.e-6f)return 81;
    a.listen.enabled=false;
    a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,64,{});
    if(monitorL[0]!=0.f||monitorL[63]!=0.f)return 82;
    a.listen.reset();a.listen.enabled=true;a.listen.volume=0.f;
    a.listen.fifo.push(loud);a.listen.fifo.push(loud);
    a.listen.audioDeviceIOCallbackWithContext(nullptr,0,monitorOut,2,N,{});
    if(monitorL[100]!=0.f)return 83;
    a.listen.enabled=false;a.listen.reset();
    a.clip.record();a.clip.record();if(a.clip.state!=Clip::Ready)return 84;
    a.cfg.bypass=false;a.cfg.enabled.fill(false);a.cfg.enabled[TrimGain]=true;a.cfg.value[TrimGain]=6;
    a.listen.enabled=true;Block heard{};
    for(bool rawMode:{true,false}){
        ui.setRawMonitor(rawMode);a.raw.fill(.1f);a.process();
        if(!a.listen.fifo.pop(heard)||heard!=(rawMode?a.raw:a.result)||a.result[100]<.18f)return 76;
    }
    a.listen.enabled=false;a.listen.reset();a.cfg=Config{};a.cfg.bypass=true;
    const float* absentIn[]{nullptr};
    float* absentOut[]{nullptr};
    a.audioDeviceIOCallbackWithContext(absentIn,1,absentOut,1,N,{});
    a.listen.audioDeviceIOCallbackWithContext(nullptr,0,absentOut,1,N,{});
    if(a.raw[100]!=0.f||a.result[100]!=0.f)return 89;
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
    // Realtek 44.1 kHz on the test laptop delivers 448 samples per callback.
    // 441 such callbacks carry exactly 448 blocks of 10 ms. Verify conservation,
    // continuity and the added bypass delay, including both interpolators.
    a.period=441;a.fill=0;a.blocks=0;
    std::array<float,448> nativeIn{},nativeOut{};
    const float* capture[]{nativeIn.data()};float* render[]{nativeOut.data()};
    double energy=0;float previous=0,largest=0;int peakAt=-1;
    for(int frame=0;frame<441;++frame){
        for(int i=0;i<448;++i){
            int j=frame*448+i;
            nativeIn[i]=j==900?.65f:j<5000?0.f:float(.22*std::sin(2*pi*441*j/44100));
        }
        a.audioDeviceIOCallbackWithContext(capture,1,render,1,448,{});
        for(int i=0;i<448;++i){
            int j=frame*448+i;float v=nativeOut[i];
            if(!std::isfinite(v))return 60;
            if(std::abs(v)>largest){largest=std::abs(v);peakAt=j;}
            if(j>=7000){energy+=v*v;if(std::abs(v-previous)>.02f)return 61;}
            previous=v;
        }
    }
    if(a.blocks!=448||a.bad||a.fill!=0||energy<4000||energy>5300||std::abs((peakAt-900)-633)>5)return 62;
    const double bridgeMs=(peakAt-900)/44.1;
    a.period=N;a.fill=0;a.carryMode=false;
    // Measure only sample delay through the internal DSP with all effects enabled.
    a.cfg.bypass=false;a.cfg.enabled.fill(true);
    for(int i=Eq3;i<Max;++i)a.cfg.enabled[i]=false; // Same conventional chain as 0.5; creative effects tested separately.
    // RNNoise suppresses stationary broadband noise. Excite it with gliding voiced harmonics.
    // Measure the fully wet chain and its aligned parallel path independently, after warm-up.
    String results="English controls and performance mode, raw/filtered routing, redo, 12 snapshots, chart invalidation, both themes, alpha mask, OBS filters, route rejection, session, undo, bypass, ordering, A/B, headphone playback, 128-frame carry, hidden rendering, geometry OK\n";
    results+="Endpoint ID mapping round trips: "+String(enumeratedEndpoints)+" active endpoints (no physical reconnect test); custom preset saved, listed, loaded and removed test fixture.\n";
    results+="44.1 kHz, 448 frames: bypass adapter round trip ms="+String(bridgeMs,3)+" blocks="+String(int(a.blocks.load()))+"\n";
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
    // Include callback adaptation, both resamplers and the full wet chain in one measurement.
    // This virtual sink is a memory buffer. No device, endpoint padding or cable delay.
    a.cfg.value[Denoise]=100.f;a.dsp=std::make_unique<Engine>();
    a.period=441;a.fill=0;a.toEngine.reset();a.fromEngine.reset();a.nativeOutput.fill(0);
    std::vector<float> stimulus(448*100),received(448*100);
    double phase=0;
    for(int frame=0;frame<100;++frame){
        for(int i=0;i<448;++i){
            const int n=frame*448+i;double t=double(n)/44100.;
            phase+=2*pi*(167+78*t+27*std::sin(31*t)+8*std::sin(72*t))/44100.;
            double sample=0;
            for(int k=1;k<=15;++k)sample+=std::sin(k*phase+.1*k*k)/(k+2);
            stimulus[n]=nativeIn[i]=float(sample*(.30+.08*std::sin(53*t)));
        }
        a.audioDeviceIOCallbackWithContext(capture,1,render,1,448,{});
        std::copy(nativeOut.begin(),nativeOut.end(),received.begin()+448*frame);
    }
    double confidence=0;int delay=-1;
    for(int lag=0;lag<4410;++lag){
        double xy=0,xx=0,yy=0;
        for(int i=13230;i<35280;i+=3){
            const double u=stimulus[i],v=received[i+lag];
            xy+=u*v;xx+=u*u;yy+=v*v;
        }
        double r=std::abs(xy)/std::sqrt(xx*yy+1.e-18);
        if(r>confidence){confidence=r;delay=lag;}
    }
    results+="44.1 kHz all effects, 448 frames, memory sink: lag samples="+String(delay)+" ms="+String(delay/44.1,3)+" correlation="+String(confidence,4)+"\n";
    ok=ok&&delay>=0&&delay<2205&&confidence>=.2&&!a.bad;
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
        : DocumentWindow("XandMe Equalizer",colour::base,allButtons),
          report(folder.getChildFile("measurement.txt")),live(useMic),seconds(duration) {
        setUsingNativeTitleBar(true);setResizable(true,true);setResizeLimits(800,398,4096,2304);setContentNonOwned(&ui,false);
        auto area=Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
        centreWithSize(std::max(800,std::min(1120,area.getWidth()-24)),std::max(398,std::min(690,area.getHeight()-54)));
        for(int i=0;i<ui.getNumChildComponents();++i){
            auto* child=ui.getChildComponent(i);
            if(child!=&ui.start)child->setEnabled(false);
        }
    }
    ~Measurement() override {juce::Timer::stopTimer();ui.audio.stop();clearContentComponent();}
    void minimisationStateChanged(bool mini)override{
        DocumentWindow::minimisationStateChanged(mini);
        ui.audio.visible=!mini;
    }
    void closeButtonPressed() override {finish(51);}
    void finish(int code){
        juce::Timer::stopTimer();ui.audio.stop();JUCEApplication::getInstance()->setApplicationReturnValue(code);JUCEApplication::quit();
    }
    void begin(){
        if(!report.getParentDirectory().createDirectory().wasOk()||report.exists()){finish(52);return;}
        auto& a=ui.audio;
        ui.cfg=preset(2);
        for(int i=Eq3;i<KindCount;++i){ui.cfg.order[ui.cfg.count-1]=i;ui.cfg.order[ui.cfg.count++]=Limit;}
        ui.cfg.enabled.fill(true);ui.refresh();
        ui.left.presets.setSelectedId(3,dontSendNotification);
        ui.start.setButtonText("Hentikan uji");
        ui.start.setEnabled(true);
        // A keyboard shortcut on a test control must not restart the stream.
        ui.start.onClick=[this]{finish(51);};ui.left.presets.onChange=nullptr;
        ui.left.mic.onChange=nullptr;ui.left.phones.onChange=nullptr;ui.left.output.onChange=nullptr;
        const String label=live?"Uji otomatis Realtek - kontrol dikunci, tanpa rekaman":"Tes sintetis tanpa mikrofon";
        setName(label);ui.say(label+" | Tutup untuk berhenti");
        setVisible(true);
        if(live){
            if(!a.type){finish(53);return;}
            a.type->scanForDevices();
            for(auto name:a.type->getDeviceNames(true))
                if(name.containsIgnoreCase("Realtek")&&microphoneName(name)){a.mic=name;break;}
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
        if(live&&(!a.io||!a.io->isPlaying()||a.bad)){finish(57);return;}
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
                    +" callback_frames="+String(a.io?a.io->getCurrentBufferSizeSamples():N)+" stream_rate="+String(a.period*100)
                    +" xruns="+String(xrun)+" input_latency_samples="+String(a.io?a.io->getInputLatencyInSamples():0)
                    +" periods_over_30ms="+String((int)a.gaps.load())+" device_error="+String(int(a.bad.load()))+"\n";
                if(a.visible.load())ui.say(String(live?"Tes mic lokal":"Simulasi")+"   "+String(int(elapsed))+" / "+String(seconds)+" dtk     CPU "+String(cpu,2)+"%     RAM "+String(peak,1)+" MB");
                if(!report.replaceWithText(summary)){finish(56);return;}
                if(elapsed>=seconds||a.bad){finish(a.bad||a.blocks.load()<unsigned(seconds*98)?57:0);return;}
            }
        }
    }
};
}
