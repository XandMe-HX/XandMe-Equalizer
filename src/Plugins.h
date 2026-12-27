#pragma once
#include "Dsp.h"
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
    explicit PluginWindow(AudioPluginInstance& p):DocumentWindow(p.getName(),Colour(0xff191f2b),closeButton) {
        setUsingNativeTitleBar(true);
        auto* view=p.hasEditor()?p.createEditorAndMakeActive():nullptr;
        if(!view)view=new GenericAudioProcessorEditor(p);
        setContentOwned(view,true);
        centreWithSize(getWidth(),getHeight());
    }
    void closeButtonPressed() override {setVisible(false);}
};
struct PluginSlot {
    std::unique_ptr<AudioPluginInstance> fx;
    std::unique_ptr<PluginWindow> window;
    PluginDescription desc;
    AudioBuffer<float> audio;
    MidiBuffer midi;
    std::atomic<bool> failed{false};
    ~PluginSlot(){reset();}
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
        if(channels<1||channels>16||p->getTotalNumOutputChannels()<1)return uiText("Format kanal VST3 tidak didukung","Unsupported VST3 channel layout");
        p->setRateAndBufferSizeDetails(rate,N);
        p->prepareToPlay(rate,N);
        reset();desc=d;
        audio.setSize(channels,N);midi.ensureSize(8192);fx=std::move(p);
        return {};
    }
    void process(Block& b) noexcept {
        if(!fx||failed.load(std::memory_order_relaxed))return;
        audio.clear();midi.clear();
        for(int i=0;i<std::min(2,fx->getTotalNumInputChannels());++i)audio.copyFrom(i,0,b.data(),N);
        try {fx->processBlock(audio,midi);}
        catch(...){failed.store(true);return;}
        const float* l=audio.getReadPointer(0);
        const float* r=audio.getReadPointer(fx->getTotalNumOutputChannels()>1?1:0);
        for(int i=0;i<N;++i)b[i]=sane((l[i]+r[i])*.5f);
    }
    void show() {
        if(!fx)return;
        if(!window)window=std::make_unique<PluginWindow>(*fx);
        window->setVisible(true);window->toFront(true);
    }
};
struct Rack {
    AudioPluginFormatManager formats;
    std::array<PluginSlot,plugins> slots{};
    Rack(){formats.addFormat(std::make_unique<VST3PluginFormat>());}
    void run(int i,Block& b) noexcept {slots[i].process(b);}
};
inline int verifyPlugin(const File& file,File report) {
    ScanJob scan;scan.start(file);
    while(!scan.tick()) Thread::sleep(25);
    if(scan.found.empty())return 24;
    Rack r;
    auto& s=r.slots[0];auto error=s.load(r.formats,scan.found.front());
    if(error.isNotEmpty()){report.appendText(error);return 25;}
    Block block{};block.fill(.12f);
    for(int i=0;i<20;++i) s.process(block);
    MemoryBlock state;s.fx->getStateInformation(state);
    if(state.getSize()>0)s.fx->setStateInformation(state.getData(),static_cast<int>(state.getSize()));
    s.show();
    if(!s.window->getContentComponent() || s.failed)return 26;
    report.appendText(s.desc.name+" scan + instantiate + 20 blocks + editor + state bytes="+String((int)state.getSize())+"\n");
    return 0;
}
}
