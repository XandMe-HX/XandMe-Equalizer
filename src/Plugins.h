#pragma once
#include "Dsp.h"
#include "PluginIPC.h"
#include <mutex>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace xm {
using namespace juce;
// Selected before constructing any window. Never switched on an audio callback.
inline bool englishUI=false;
inline const char* uiText(const char* id,const char* en) noexcept {return englishUI?en:id;}
inline const char* filterLabel(int id){
    static constexpr const char* names[]={"High-pass","50 Hz hum","De-click","RNNoise","Reduce echo tail","Noise gate","Equalizer","Compressor","AGC","Limiter","Gain","Expander","Echo","Notch","Opto","Vocal lift","Pitch shift","3-band EQ","De-esser","SpeexDSP","Invert polarity","Robot","Reverb","Saturation"};
    static_assert(std::size(names)==KindCount);
    return englishUI?names[id]:ranges[id].name;
}
inline File home() {
    return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("XandMe Equalizer");
}
inline File executable(){return File::getSpecialLocation(File::currentExecutableFile);}
inline File reply(const String& token){ return home().getChildFile("scan-"+token+".xml"); }
inline bool candidate(const File& f) {
    return f.exists() && f.hasFileExtension("vst3") && !f.getFullPathName().startsWith("\\\\");
}
// Never use a preset path as an executable. Scans only start from an explicit file selection.
inline int probe(const String& token,const File& file) {
    if(token.length()!=32||!token.containsOnly("0123456789abcdef")||!candidate(file)) return 21;
    OwnedArray<PluginDescription> results;
    VST3PluginFormat format;
    format.findAllTypesForFile(results,file.getFullPathName());
    XmlElement root("SCAN");
    for(auto* d:results) if(!d->isInstrument)
        root.addChildElement(d->createXml().release());
    if(!root.getNumChildElements())return 22;
    return root.writeTo(reply(token))?0:23;
}
struct ScanJob {
    std::vector<File> queue;
    std::vector<PluginDescription> found;
    ChildProcess child;
    int failed=0;
    String token;
    double deadline=0;
    bool busy=false;
    File selected;
    ~ScanJob(){cancel();}
    void cancel() {
        queue.clear();
        if(busy) {child.kill();child.waitForProcessToFinish(1000);reply(token).deleteFile();busy=false;}
    }
    void start(const File& f) {
        cancel();found.clear();failed=0;
        if(candidate(f)) queue.push_back(f);
        else if(f.isDirectory()) {
            VST3PluginFormat fmt;
            auto paths=fmt.searchPathsForPlugins(FileSearchPath(f.getFullPathName()),true,false);
            for(auto path:paths) {
                File file(path);
                if(candidate(file))queue.push_back(file);
                if(queue.size()>=512) break;
            }
        }
    }
    bool tick() {
        if(busy) {
            if(child.isRunning() && Time::getMillisecondCounterHiRes()<deadline) return false;
            if(child.isRunning()) {child.kill(); child.waitForProcessToFinish(500);}
            File result=reply(token);
            size_t before=found.size();
            if(child.getExitCode()==0 && result.getSize()>0 && result.getSize()<1024*1024) {
                auto xml=parseXML(result);
                if(xml&&xml->hasTagName("SCAN")) for(auto* node:xml->getChildIterator()) {
                    PluginDescription d;
                    if(d.loadFromXml(*node)&&d.pluginFormatName=="VST3"&&File::isAbsolutePath(d.fileOrIdentifier)) {
                        File resolved(d.fileOrIdentifier);
                        if(resolved==selected || (selected.isDirectory()&&resolved.isAChildOf(selected))){
                            d.fileOrIdentifier=selected.getFullPathName();found.push_back(d);
                        }
                    }
                }
            }
            if(found.size()==before)++failed;
            result.deleteFile();busy=false;
        }
        if(queue.empty()) return true;
        selected=queue.back();queue.pop_back();
        token=Uuid().toString().toLowerCase();
        deadline=Time::getMillisecondCounterHiRes()+15000;
        busy=child.start(StringArray{executable().getFullPathName(),"--probe",token,selected.getFullPathName()},0);
        if(!busy)++failed;
        return false;
    }
};
struct PluginWindow final : DocumentWindow {
    bool native=false;
    explicit PluginWindow(AudioPluginInstance& p):DocumentWindow(p.getName(),Colour(0xff191f2b),closeButton) {
        setUsingNativeTitleBar(true);
        auto* view=p.hasEditor()?p.createEditorAndMakeActive():nullptr;
        native=view!=nullptr;
        if(!view)view=new GenericAudioProcessorEditor(p);
        setContentOwned(view,true);
        centreWithSize(getWidth(),getHeight());
    }
    void closeButtonPressed() override {setVisible(false);}
};
struct LocalPlugin {
    std::unique_ptr<AudioPluginInstance> fx;
    std::unique_ptr<PluginWindow> window;
    PluginDescription desc;
    AudioBuffer<float> audio;
    MidiBuffer midi;
    std::atomic<bool> failed{false};
    ~LocalPlugin(){reset();}
    void reset() {
        window.reset();
        if(fx) fx->releaseResources();
        fx.reset();failed=false;
    }
    String load(AudioPluginFormatManager& manager,const PluginDescription& d) {
        String error;
        auto p=manager.createPluginInstance(d,rate,N,error);
        if(!p)return error.isEmpty()?uiText("VST3 gagal dimuat","VST3 failed to load"):error;
        p->disableNonMainBuses();
        auto io=p->getBusesLayout();
        if(io.inputBuses.isEmpty()||io.outputBuses.isEmpty()) return uiText("Plugin ini bukan efek audio","This plugin is not an audio effect");
        io.inputBuses.set(0,AudioChannelSet::stereo());io.outputBuses.set(0,AudioChannelSet::stereo());
        if(!p->setBusesLayout(io)) {
            io.inputBuses.set(0,AudioChannelSet::mono());io.outputBuses.set(0,AudioChannelSet::mono());
            p->setBusesLayout(io);
        }
        int channels=std::max(p->getTotalNumInputChannels(),p->getTotalNumOutputChannels());
        if(channels<1||channels>16||p->getTotalNumInputChannels()<1||p->getTotalNumOutputChannels()<1)return uiText("Format kanal VST3 tidak didukung","Unsupported VST3 channel layout");
        p->setRateAndBufferSizeDetails(rate,N);
        p->prepareToPlay(rate,N);
        reset();desc=d;
        audio.setSize(channels,N);midi.ensureSize(8192);fx=std::move(p);
        return {};
    }
    bool process(Block& b) noexcept {
        if(!fx||failed.load(std::memory_order_relaxed))return false;
        audio.clear();midi.clear();
        for(int i=0;i<std::min(2,fx->getTotalNumInputChannels());++i)audio.copyFrom(i,0,b.data(),N);
        try {fx->processBlock(audio,midi);}
        catch(...){failed.store(true);return false;}
        const float* l=audio.getReadPointer(0);
        const float* r=audio.getReadPointer(fx->getTotalNumOutputChannels()>1?1:0);
        for(int i=0;i<N;++i)b[i]=sane((l[i]+r[i])*.5f);
        return true;
    }
    void show() {
        if(!fx)return;
        if(!window)window=std::make_unique<PluginWindow>(*fx);
        window->setVisible(true);window->toFront(true);
    }
};
// All third-party code, including state and native editor, lives in this worker.
struct PluginWorker final : private Timer,private Thread {
    PluginTransport ipc;
    AudioPluginFormatManager formats;
    LocalPlugin plugin;
    std::mutex control;
    explicit PluginWorker():Thread("XandMe plugin DSP"){formats.addFormat(std::make_unique<VST3PluginFormat>());}
    ~PluginWorker() override {stopTimer();stopThread(300);}
    bool begin(const String& token){
        if(token.length()!=32||!token.containsOnly("0123456789abcdef")||!ipc.open(token.toWideCharPointer()))return false;
        auto& x=*ipc.exchange;
        auto fail=[&]{x.status.store(2,std::memory_order_release);return false;};
        if(!x.metadataSize||x.metadataSize>=PluginExchange::metadataLimit||x.initialSize>PluginExchange::stateLimit)return fail();
        auto xml=parseXML(String::fromUTF8(x.metadata.data(),int(x.metadataSize)));
        PluginDescription desc;
        if(!xml||!desc.loadFromXml(*xml)||desc.pluginFormatName!="VST3"||!candidate(File(desc.fileOrIdentifier)))return fail();
        try{
            if(plugin.load(formats,desc).isNotEmpty())return fail();
            if(x.initialSize)plugin.fx->setStateInformation(x.state.data(),int(x.initialSize));
            x.latencySamples.store(unsigned(std::max(0,plugin.fx->getLatencySamples())),std::memory_order_release);
        }catch(...){return fail();}
        startThread();startTimer(20);
        x.status.store(1,std::memory_order_release);return true;
    }
    void run() override{
        PluginPacket work;
        while(!threadShouldExit()){
            if(!ipc.exchange->input.pop(work)){Thread::sleep(1);continue;}
            work.processed=false;
            if(std::unique_lock<std::mutex> lock(control,std::try_to_lock);lock.owns_lock())work.processed=plugin.process(work.samples);
            ipc.exchange->output.push(work);
        }
    }
    void timerCallback() override{
        auto& x=*ipc.exchange;
        auto cmd=x.commands.exchange(0,std::memory_order_acq_rel);
        if(cmd&4){stopTimer();signalThreadShouldExit();JUCEApplication::quit();return;}
        if(cmd&1){std::lock_guard<std::mutex> lock(control);try{plugin.show();x.editorStatus.store(plugin.window&&plugin.window->getContentComponent()?(plugin.window->native?1:3):2,std::memory_order_release);}catch(...){x.editorStatus.store(2,std::memory_order_release);}}
        if(cmd&2){
            std::lock_guard<std::mutex> lock(control);
            MemoryBlock state;
            try{plugin.fx->getStateInformation(state);
                x.stateSize=state.getSize()<=PluginExchange::stateLimit?unsigned(state.getSize()):PluginExchange::stateLimit+1;
                if(x.stateSize&&x.stateSize<=PluginExchange::stateLimit)std::memcpy(x.state.data(),state.getData(),x.stateSize);
            }catch(...){x.stateSize=PluginExchange::stateLimit+1;}
            x.revision.fetch_add(1,std::memory_order_release);
        }
        if(std::unique_lock<std::mutex> lock(control,std::try_to_lock);lock.owns_lock()&&plugin.fx)x.latencySamples.store(unsigned(std::max(0,plugin.fx->getLatencySamples())),std::memory_order_release);
        if(plugin.failed)x.status.store(2,std::memory_order_release);
    }
};
struct PluginSlot {
    PluginTransport ipc;
    PluginPipeline pipeline;
    PluginDescription desc;
    std::atomic<bool> failed{false};
    std::atomic<unsigned> missed{0};
    bool statePending=false;unsigned pendingRevision=0;
    bool loaded() const noexcept {return ipc.exchange!=nullptr;}
    unsigned latencySamples() const noexcept {return loaded()?ipc.exchange->latencySamples.load(std::memory_order_acquire):0;}
    void reset(){ipc.close();pipeline={};failed=false;missed=0;statePending=false;}
    String load(AudioPluginFormatManager&,const PluginDescription& d,const MemoryBlock& initial={}){
        reset();auto token=Uuid().toString().toLowerCase();
        auto xml=d.createXml();auto metadata=xml->toString();auto size=metadata.getNumBytesAsUTF8();
        if(size>=PluginExchange::metadataLimit||initial.getSize()>PluginExchange::stateLimit||!ipc.create(token.toWideCharPointer()))
            return uiText("Gagal menyiapkan ruang plugin","Could not allocate plugin transport");
        auto& x=*ipc.exchange;
        x.metadataSize=unsigned(size);std::memcpy(x.metadata.data(),metadata.toRawUTF8(),size);
        x.initialSize=unsigned(initial.getSize());if(x.initialSize)std::memcpy(x.state.data(),initial.getData(),x.initialSize);
        if(!ipc.launch(token.toWideCharPointer())){reset();return uiText("Proses plugin gagal dimulai","Could not start isolated plugin");}
        // Bounded startup, outside the real-time callback. No foreign DLL is loaded here.
        auto until=Time::getMillisecondCounterHiRes()+6000;
        while(ipc.alive()&&x.status.load(std::memory_order_acquire)==0&&Time::getMillisecondCounterHiRes()<until)Thread::sleep(10);
        if(x.status.load(std::memory_order_acquire)!=1){reset();return uiText("Plugin gagal dimuat atau timeout","Plugin failed to load or timed out");}
        desc=d;return {};
    }
    void poll(){if(loaded()&&(!ipc.alive()||ipc.exchange->status.load(std::memory_order_acquire)==2))failed=true;}
    void suspend() noexcept {pipeline.suspend();}
    void process(Block& b) noexcept {
        if(!loaded())return;
        pipeline.run(*ipc.exchange,b,!failed.load(std::memory_order_relaxed));
        missed.store(pipeline.missed,std::memory_order_relaxed);
    }
    bool state(MemoryBlock& result){
        if(!loaded()||failed||!ipc.alive())return false;
        auto& x=*ipc.exchange;
        if(!statePending){pendingRevision=x.revision.load(std::memory_order_acquire);x.commands.fetch_or(2,std::memory_order_release);statePending=true;}
        auto rev=pendingRevision;
        auto until=Time::getMillisecondCounterHiRes()+600;
        while(ipc.alive()&&x.revision.load(std::memory_order_acquire)==rev&&Time::getMillisecondCounterHiRes()<until)Thread::sleep(5);
        if(x.revision.load(std::memory_order_acquire)==rev)return false;
        statePending=false;if(x.stateSize>PluginExchange::stateLimit)return false;
        result.replaceAll(x.state.data(),x.stateSize);return true;
    }
    void show(){if(loaded()&&!failed){ipc.exchange->editorStatus.store(0,std::memory_order_release);ipc.exchange->commands.fetch_or(1,std::memory_order_release);}}
};
struct Rack {
    AudioPluginFormatManager formats;
    std::array<PluginSlot,plugins> slots{};
    void run(int i,Block& b) noexcept {slots[i].process(b);}
};
inline int verifyPlugin(const File& file,File report) {
    ScanJob scan;scan.start(file);
    while(!scan.tick()) Thread::sleep(25);
    if(scan.found.empty())return 24;
    Rack r;auto& s=r.slots[0];auto error=s.load(r.formats,scan.found.front());
    if(error.isNotEmpty()){report.appendText(error);return 25;}
    Block block{},dry{};dry.fill(.12f);
    for(int i=0;i<20;++i){
        block=dry;s.process(block);
        const auto until=Time::getMillisecondCounterHiRes()+100;
        while(!s.ipc.exchange->output.available()&&s.ipc.alive()&&Time::getMillisecondCounterHiRes()<until)Thread::sleep(1);
        if(!s.ipc.exchange->output.available())return 30;
    }
    if(s.missed.load()!=0)return 30; // response matched in each of 19 non-priming blocks; not a 10 ms deadline benchmark.
    report.appendText("SCAN and 20 packet round trips passed: "+s.desc.name+"\n");
    MemoryBlock state;if(!s.state(state)){
        report.appendText("State failed: alive="+String(int(s.ipc.alive()))+" size="+String(s.ipc.exchange->stateSize)+" revision="+String(s.ipc.exchange->revision.load())+"\n");return 26;
    }
    report.appendText("State read: "+String(int(state.getSize()))+" bytes\n");
    s.show();const auto editorDeadline=Time::getMillisecondCounterHiRes()+5000;
    while(s.ipc.alive()&&s.ipc.exchange->editorStatus.load()==0&&Time::getMillisecondCounterHiRes()<editorDeadline)Thread::sleep(10);
    s.poll();
    if(s.failed||!s.ipc.alive()||s.ipc.exchange->editorStatus.load()!=1){
        report.appendText("Native editor failed: alive="+String(int(s.ipc.alive()))+" status="+String(s.ipc.exchange->editorStatus.load())+" (0 pending, 2 error, 3 generic)\n");return 26;
    }
    report.appendText("Native editor attached\n");
    if(s.load(r.formats,scan.found.front(),state).isNotEmpty())return 29;
    for(int i=0;i<4;++i){block=dry;s.process(block);Thread::sleep(10);}
    // Force a worker termination; the host must survive and output delayed dry data.
    s.ipc.terminateForTest();
    for(int i=0;i<100&&s.ipc.alive();++i)Thread::sleep(10);
    s.poll();if(!s.failed)return 27;
    block=dry;s.process(block);block=dry;s.process(block);
    if(block!=dry)return 28;
    report.appendText(s.desc.name+" isolated scan + 20 worker round trips + confirmed native editor + state bytes="+String((int)state.getSize())+" + forced worker termination + dry fallback\n");
    return 0;
}
}
