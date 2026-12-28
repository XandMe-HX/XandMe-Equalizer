#pragma once
#include "Controls.h"
#include "Obs.h"

namespace xm {
struct Panel final : Component,private Timer,private AudioIODeviceType::Listener {
    Image mark=headerMark();
    Session session;
    Config& cfg=session.cfg;
    Stream audio;
    Graph plot{cfg};
    FilterList list{cfg};
    Left left;
    SmoothPane sidebar,filters;
    Meters meters;
    ComboBox band;
    Slider hz,db,q;
    TextButton undo{uiText("Urungkan","Undo")},bypass{"Bypass"},more{uiText("Pengaturan","Settings")},help{uiText("Panduan","Guide")},add{"+ Filter"},vst{"+ VST3"};
    TextButton start{uiText("Mulai audio","Start audio")},mode{uiText("Tema","Theme")},obs{"OBS Studio"};
    Label status;
    double animation=-1,settingsFade=-1,lastCheck=0;
    bool statusError=false,shownDirectReady=false,shownAudioActive=false;
    TooltipWindow tips{this,550};
    std::deque<Session> history,redoStack;
    String monitorEndpoint;
    std::vector<File> customPresets;
    void setRawMonitor(bool raw){
        session.rawMonitor=raw;audio.listen.rawMonitor=raw;audio.listen.flush=true;
        left.source.setButtonText(raw?uiText("Asli","Raw"):uiText("Hasil","Filtered"));
        left.source.setToggleState(raw,dontSendNotification);
    }
    ScanJob scan;
    std::unique_ptr<FileChooser> chooser;
    std::unique_ptr<Component> settingsOverlay;
    bool pending=false,wantsAudio=false,wantsMonitor=false,scanning=false,preview=false;
    std::atomic<bool> listChanged{false};
    bool keyOK=false;
    int ticks=0,restoreSlot=-1;
    unsigned meterTick=0;
    unsigned checkpoint=0;
    std::function<void()> hide,exit;
    std::function<bool(int)> bindBypass;
    Component::SafePointer<Panel> self(){return this;}
    explicit Panel(bool test=false):preview(test) {
        bool restored=!test&&session.load(Session::settings(),true);
        for(Component* c:std::array<Component*,17>{&sidebar,&filters,&meters,&band,&hz,&db,&q,&plot,&undo,&bypass,&more,&help,&add,&vst,&status,&left,&list}) {
            if(c!=&left&&c!=&list)addAndMakeVisible(*c);
        }
        addAndMakeVisible(start);start.setComponentID("transport");meters.pet=session.pet;
        addMouseListener(this,true);
        addAndMakeVisible(mode);addAndMakeVisible(obs);
        mode.setComponentID("theme");mode.onClick=[this]{session.followSystem=false;setTheme(!session.light);};
        obs.setTooltip(uiText("Pilih rantai asli OBS atau impor parameter ke XandMe","Use native OBS filters or import settings"));
        obs.onClick=[this]{obsMenu();};
        for(auto* b:{&help,&more,&undo,&bypass,&obs})b->setComponentID("quiet");
        sidebar.setViewedComponent(&left,false);filters.setViewedComponent(&list,false);
        for(auto* v:{&filters,&sidebar}){v->setScrollBarsShown(true,false);v->setScrollBarThickness(10);}
        for(int i=1;i<=10;++i)band.addItem("Band "+String(i),i);
        band.setTitle(uiText("Band EQ","EQ band"));
        setup(hz,uiText("Frekuensi","Frequency"),20,20000,1," Hz",1000);setup(db,uiText("Penguatan","Gain"),-15,15,.1," dB");setup(q,uiText("Lebar band Q","Bandwidth Q"),.2,12,.05," Q",1);
        band.onChange=[this]{plot.band=std::max(0,band.getSelectedItemIndex());selectBand();};
        for(auto* s:{&hz,&db,&q}){
            s->onDragStart=[this]{remember();};
            s->onValueChange=[this,s]{
                if(!s->isMouseButtonDown())remember();
                cfg.bands[plot.band]={float(hz.getValue()),float(db.getValue()),float(q.getValue())};
                adjust();
            };
        }
        plot.begin=[this]{remember();};plot.selected=[this]{selectBand();};
        plot.change=[this]{selectBand();adjust();};
        list.remember=[this]{remember();};list.changed=[this]{refresh();adjust();};list.adjust=[this]{adjust();};
        list.remove=[this](int id){removeFilter(id);};list.edit=[this](int id){
            auto& s=audio.rack.slots[id-Builtins];
            if(s.loaded()&&!s.failed)s.show();else recallPlugin(id);
        };
        status.setFont(font(14));status.setJustificationType(Justification::centredLeft);
        left.presets.onChange=[this]{
            int selected=left.presets.getSelectedId();
            if(selected>=100){int index=selected-100;if(index<int(customPresets.size()))loadPreset(customPresets[index],selected);return;}
            int p=left.presets.getSelectedItemIndex();if(p<0||p>=presetCount)return;
            remember();Config next=preset(p);
            for(int n=0;n<cfg.count;++n){
                int id=cfg.order[n];if(id<Builtins)continue;
                int at=next.index(Limit);if(at<0)at=next.count;for(int j=next.count;j>at;--j)next.order[j]=next.order[j-1];next.order[at]=id;++next.count;next.enabled[id]=cfg.enabled[id];
            }
            for(int i=0;i<Builtins;++i)session.labels[i].clear();cfg=next;refresh();publish();
        };
        left.save.onClick=[this]{filePreset(true);};left.load.onClick=[this]{filePreset(false);};
        setRawMonitor(session.rawMonitor);
        left.source.onClick=[this]{setRawMonitor(!session.rawMonitor);};
        left.phones.onChange=[this]{
            session.headphones=left.phones.getSelectedId()==1?String{}:left.phones.getText();
            session.headphonesId=endpointId(session.headphones,false);
            audio.listen.enabled=false;audio.listen.flush=true;
            Stream::closeDevice(audio.monitor);audio.listen.error=false;
            if(audio.clip.state>=Clip::PlayA)audio.clip.state=Clip::Ready;
            monitorEndpoint=resolveMonitor();
            if(wantsMonitor&&audio.io)syncMonitor();
            else say(uiText("Output monitor dipilih. Aktifkan Dengar untuk memulai.","Monitor device selected. Turn on Listen to begin."));
            activity();
        };
        left.mic.onChange=[this]{
            session.mic=left.mic.getText();session.micId=endpointId(session.mic,true);reopen();
        };
        left.output.onChange=[this]{
            session.directMic=left.output.getSelectedId()==2;
            session.cable=left.output.getSelectedId()>2?left.output.getText():String{};
            session.cableId=endpointId(session.cable,false);reopen();
        };
        left.route.onClick=[this]{
            if(session.directMic)AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Direct Mic",audio.directReady.load()?uiText("Direct Mic aktif. Pilih mikrofon fisik yang sama di aplikasi lain.","Direct Mic is active. Select the same physical microphone in other applications."):uiText("APO belum aktif. Pemasangan dan verifikasi administrator terpisah diperlukan. Pilih Tes lokal untuk menguji.","APO is not active. Separate administrator provisioning and verification is needed. Choose Local test to check."));
            else URL("https://vb-audio.com/Cable/").launchInDefaultBrowser();
        };
        start.onClick=[this]{session.guided=true;wantsAudio=!wantsAudio;if(!wantsAudio)wantsMonitor=false;reopen();};
        left.volume.setValue(session.monitorVolume,dontSendNotification);
        audio.listen.volume=float(session.monitorVolume)*.01f;
        left.volume.onValueChange=[this]{session.monitorVolume=int(left.volume.getValue());audio.listen.volume=float(session.monitorVolume)*.01f;};
        left.monitor.onClick=[this]{
            wantsMonitor=left.monitor.getToggleState();
            if(wantsMonitor){
                // Save intent before reopen: Stream::stop clears actual playback.
                if(ensureAudio()&&!audio.listen.enabled)syncMonitor();
            }else {
                audio.listen.enabled=false;audio.listen.flush=true;
                if(audio.clip.state<Clip::PlayA){Stream::closeDevice(audio.monitor);audio.listen.error=false;}
                say(uiText("Monitor mati","Monitor off"));
            }
            activity();
        };
        left.rec.onClick=[this]{auto state=audio.clip.state.load();if(state==Clip::Recording||state==Clip::Begin||ensureAudio())audio.clip.record();activity();};
        left.a.onClick=[this]{play(Clip::PlayA);};left.b.onClick=[this]{play(Clip::PlayB);};
        undo.onClick=[this]{undoLast();};
        bypass.onClick=[this]{toggle();};bypass.setTooltip(String(uiText("Lewati seluruh rantai | Ctrl+Alt+","Bypass all filters | Ctrl+Alt+"))+String::charToString(juce_wchar(session.bypassKey)));
        more.onClick=[this]{settings();};help.onClick=[this]{guide();};
        add.onClick=[this]{addFilter();};vst.onClick=[this]{pluginMenu();};
        motionChanged();setTheme(session.light);
        if(!test&&audio.type){audio.type->addListener(this);listChanged=true;}
        else {left.output.addItem(uiText("Tes lokal","Local test"),1);left.output.setSelectedId(1,dontSendNotification);}
        if(!restored)cfg=preset(4);
        if(!test)reloadPresets();
        if(!hasVst()){
            auto current=session.encode(false);
            for(int i=0;i<presetCount;++i){
                Session item;item.cfg=preset(i);
                if(item.encode(false)==current){left.presets.setSelectedId(i+1,dontSendNotification);break;}
            }
        }
        say(!session.guided?uiText("Pakai earphone, lalu pilih Dengar untuk mencoba suara.","Put on headphones and select Listen to try your mic."):uiText("Siap. Klik Mulai audio.","Ready. Select Start audio."));
        meters.info=uiText("Audio tidak aktif","Audio inactive");
        refresh();activity();
        if(!test)startTimer(40);
        setSize(1120,690);
    }
    ~Panel() override {
        stopTimer();removeMouseListener(this);
        if(!preview&&audio.type)audio.type->removeListener(this);
        scan.cancel();audio.stop();
        if(!preview){storePlugins();session.save(Session::settings(),true);}
        sidebar.setViewedComponent(nullptr,false);filters.setViewedComponent(nullptr,false);
    }
    void setTheme(bool light){
        session.light=light;
        if(auto* theme=dynamic_cast<Theme*>(&LookAndFeel::getDefaultLookAndFeel()))theme->apply(light);
        start.setColour(TextButton::buttonColourId,colour::ink);
        start.setColour(TextButton::textColourOffId,colour::base);
        status.setColour(Label::textColourId,statusError?colour::amber:colour::muted);
        mode.setTitle(light?uiText("Mode gelap","Dark mode"):uiText("Mode terang","Light mode"));mode.setTooltip(mode.getTitle());
        sendLookAndFeelChange();repaint();
    }
    void motionChanged(){
        bool move=session.motion!=2&&motionEnabled();
        filters.animate=sidebar.animate=move;
        if(auto* theme=dynamic_cast<Theme*>(&getLookAndFeel()))theme->premiumMotion=move&&session.motion==0;
        for(auto& r:list.rows)r.spotlight=move&&session.motion==0;
        if(!move){animation=settingsFade=-1;plot.reveal=1;sidebar.setAlpha(1);filters.setAlpha(1);start.setAlpha(1);plot.repaint();if(settingsOverlay)settingsOverlay->setAlpha(1);}
    }
    void entrance(){
        if(!preview&&audio.visible.load()&&session.motion!=2&&motionEnabled()){animation=Time::getMillisecondCounterHiRes();plot.reveal=0;if(session.motion==0){sidebar.setAlpha(.82f);filters.setAlpha(.82f);start.setAlpha(.82f);}startTimer(16);}
    }
    void say(String text,bool error=false){
        statusError=error;
        status.setColour(Label::textColourId,error?colour::amber:colour::muted);
        status.setText(text,dontSendNotification);status.setTooltip(text);
    }
    void guide() {
        session.guided=true;
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Mulai dengan mikrofonmu","Start with your microphone"),
            String(uiText("1. Pilih mikrofon fisik dan preset. Klik Mulai audio.\n\n","1. Choose a physical microphone and a preset. Select Start audio.\n\n"))
            + uiText("2. Direct Mic: setelah APO terpasang dan status aktif, pilih mikrofon fisik yang sama di Discord atau OBS. Tes lokal tidak mengirim audio. VB-CABLE tetap opsional. Gunakan headphone sebagai keluaran Windows.\n\n","2. Direct Mic: once the APO is installed and active, choose the same physical microphone in Discord or OBS. Local test sends no audio. VB-CABLE remains optional. Keep Windows playback on headphones.\n\n")
            + uiText("3. Gunakan headphone dengan volume rendah untuk tes A/B. Rekaman hanya di RAM. Tombol X keluar sepenuhnya. Minimalkan ke taskbar atau pilih Pengaturan > Simpan ke tray.\n\n","3. Test A/B at low volume on headphones. Clips stay in RAM. X exits completely. Minimize to the taskbar or use Settings > Hide to tray.\n\n")
            + uiText("4. OBS Studio menyediakan skrip asli dan impor setelan. Untuk ReaPlugs gunakan Mic/Aux > Filter > Buka antarmuka plugin di OBS. Editor VST3 ada di baris plugin XandMe.\n\n","4. Use the OBS script or import settings. For ReaPlugs select Mic/Aux > Filters > Open Plugin Interface in OBS. VST3 editors open from the filter row.\n\n")
            + uiText("Geser titik EQ untuk mengubah Hz dan dB. Q mengatur lebar band. Ctrl+Alt+B untuk bypass. Ctrl+Z untuk urungkan.","Drag EQ points to set frequency and gain. Q controls bandwidth. Ctrl+Alt+B bypasses filters. Ctrl+Z undoes a change."),
            uiText("Mengerti","Got it"),this);
    }
    void audioDeviceListChanged()override{listChanged=true;}
    String endpointId(const String& name,bool input)const{
        return audio.type?juce::xandmeWasapiEndpoint(audio.type.get(),name,input,false):String{};
    }
    String endpointName(const String& id,bool input)const{
        return audio.type?juce::xandmeWasapiEndpoint(audio.type.get(),id,input,true):String{};
    }
    String chosenName(const String& name,const String& id,bool input)const{
        // With a persisted ID never silently select another device of the same name.
        if(id.isNotEmpty())return endpointName(id,input);
        return audio.type&&audio.type->getDeviceNames(input).contains(name)?name:String{};
    }
    void restoreEndpoint(String& name,String& id,bool input){
        if(id.isNotEmpty()){
            auto current=endpointName(id,input);
            if(current.isNotEmpty())name=current;
        }else if(name.isNotEmpty())id=endpointId(name,input);
    }
    String resolveMonitor(){
        if(!audio.type)return {};
        auto names=audio.type->getDeviceNames(false);
        int idx=session.headphones.isEmpty()&&session.headphonesId.isEmpty()?audio.type->getDefaultDeviceIndex(false):names.indexOf(chosenName(session.headphones,session.headphonesId,false));
        return idx>=0&&idx<names.size()&&monitorName(names[idx])?names[idx]:String{};
    }
    void devices(){
        if(!audio.type)return;
        listChanged.exchange(false);audio.type->scanForDevices();
        auto inputs=audio.type->getDeviceNames(true),outputs=audio.type->getDeviceNames(false);
        auto& l=left;l.mic.clear(dontSendNotification);l.output.clear(dontSendNotification);l.phones.clear(dontSendNotification);
        l.output.addItem(uiText("Tes lokal","Local test"),1);
        l.output.addItem(uiText("Direct Mic (APO uji)","Direct Mic (APO test)"),2);
        l.phones.addItem(uiText("Bawaan Windows","Windows default"),1);
        restoreEndpoint(session.mic,session.micId,true);
        restoreEndpoint(session.cable,session.cableId,false);
        restoreEndpoint(session.headphones,session.headphonesId,false);
        if(session.micId.isEmpty()&&!microphoneName(session.mic))session.mic.clear();
        if(session.cableId.isEmpty()&&!cableName(session.cable))session.cable.clear();
        for(auto name:inputs)if(microphoneName(name))l.mic.addItem(name,l.mic.getNumItems()+1);
        for(auto name:outputs){
            if(cableName(name))l.output.addItem(name,l.output.getNumItems()+1);
            else if(monitorName(name))l.phones.addItem(name,l.phones.getNumItems()+1);
        }
        if(session.mic.isEmpty()&&session.micId.isEmpty()&&l.mic.getNumItems()>0){session.mic=l.mic.getItemText(0);session.micId=endpointId(session.mic,true);}
        // A new session starts locally. Only an explicit cable selection can send audio.
        auto set=[this](ComboBox& box,const String& name,const String& id,bool input){
            auto selected=chosenName(name,id,input);
            for(int i=0;i<box.getNumItems();++i)if(selected.isNotEmpty()&&box.getItemText(i)==selected){box.setSelectedItemIndex(i,dontSendNotification);return;}
            box.setSelectedId(0,dontSendNotification);
            box.setTextWhenNothingSelected(name.isEmpty()?String(uiText("Pilih perangkat","Select device")):String(uiText("Terputus: ","Disconnected: "))+name);
        };
        monitorEndpoint=resolveMonitor();
        if(audio.monitor&&(audio.headphones!=monitorEndpoint||
            audio.type->getIndexOfDevice(audio.monitor.get(),false)!=outputs.indexOf(monitorEndpoint)))audio.listen.error=true;
        l.phones.setTooltip(monitorEndpoint.isEmpty()?uiText("Pilih output fisik","Choose a physical output"):monitorEndpoint);
        set(l.mic,session.mic,session.micId,true);
        if(session.headphones.isEmpty()&&session.headphonesId.isEmpty())l.phones.setSelectedId(1,dontSendNotification);else set(l.phones,session.headphones,session.headphonesId,false);
        if(session.directMic)l.output.setSelectedId(2,dontSendNotification);else if(session.cable.isEmpty()&&session.cableId.isEmpty())l.output.setSelectedId(1,dontSendNotification);else set(l.output,session.cable,session.cableId,false);
        activity();
    }
    void reopen(){
        audio.stop();pending=false;meterTick=0;lastCheck=Time::getMillisecondCounterHiRes();checkpoint=audio.blocks.load();
        audio.mic=chosenName(session.mic,session.micId,true);
        audio.directMode=session.directMic;audio.micEndpoint=session.micId;
        audio.cable=session.directMic?String{}:chosenName(session.cable,session.cableId,false);
        audio.headphones=monitorEndpoint;
        String error;
        if(wantsAudio){
            if(!audio.type||!audio.type->getDeviceNames(true).contains(audio.mic)||
              (!session.directMic&&(session.cable.isNotEmpty()||session.cableId.isNotEmpty())&&audio.cable.isEmpty()))
                error=uiText("Menunggu perangkat yang dipilih. Periksa sambungan atau pilih perangkat lain.","Waiting for the device. Check its connection or select another device.");
            else error=audio.start(cfg);
            if(error.isEmpty()&&wantsMonitor)error=activateMonitor();
        }else{wantsMonitor=false;audio.listen.enabled=false;}
        if(!audio.io){
            meters.in=meters.out=0;meters.info=uiText("Audio tidak aktif","Audio inactive");
            plot.levels.fill(0);plot.ring.fill(0);plot.repaint();meters.repaint();
        }
        if(error.isNotEmpty())say(error,true);
        else say(!wantsAudio?uiText("Audio berhenti","Audio stopped"):session.directMic?uiText("Direct Mic: menunggu sinyal bersih APO","Direct Mic: waiting for clean APO signal"):session.cable.isEmpty()?uiText("Tes lokal aktif | Suara belum dikirim ke aplikasi lain","Local test active | Audio stays in this app"):uiText("Aktif | Pilih CABLE Output di Discord atau OBS","Active | Select CABLE Output in Discord or OBS"));
        start.setButtonText(wantsAudio?uiText("Hentikan audio","Stop audio"):uiText("Mulai audio","Start audio"));
        activity();repaint(0,0,getWidth(),54);
    }
    bool ensureAudio(){
        if(!audio.io||!audio.io->isPlaying()){session.guided=true;wantsAudio=true;reopen();}
        return audio.io&&audio.io->isPlaying();
    }
    String activateMonitor(){
        audio.headphones=monitorEndpoint;
        auto error=audio.openMonitor();
        if(error.isEmpty()){if(!audio.listen.enabled.exchange(true))audio.listen.flush=true;}
        else audio.listen.enabled=false;
        return error;
    }
    void syncMonitor(){
        auto error=activateMonitor();
        if(error.isNotEmpty())say(error,true);
        else say(uiText("Monitor aktif. Pakai earphone. Turunkan volume bila suara berulang.","Monitor on. Use headphones. Reduce volume if you hear feedback."));
    }
    bool monitorReady(){
        audio.headphones=monitorEndpoint;auto error=audio.openMonitor();
        if(error.isNotEmpty()){say(error,true);return false;}return true;
    }
    void play(int mode){
        if(audio.clip.state.load()!=mode&&!monitorReady())return;
        if(audio.clip.requestPlayback(mode))audio.listen.flush=true;
        activity();
    }
    void activity(){
        auto state=audio.clip.state.load();
        bool active=audio.io&&audio.io->isPlaying();
        bool ready=!preview&&(active||session.mic.isNotEmpty());
        const bool directReady=active&&session.directMic&&audio.directReady.load();
        if(shownDirectReady!=directReady||shownAudioActive!=active){
            shownDirectReady=directReady;shownAudioActive=active;
            if(audio.visible.load())repaint(split()+174,14,124,25);
        }
        left.route.setButtonText(session.directMic?uiText("Status Direct Mic","Direct Mic status"):uiText("Opsi VB-CABLE","VB-CABLE option"));
        left.monitor.setEnabled(!preview&&(wantsMonitor||(ready&&monitorEndpoint.isNotEmpty())));
        left.monitor.setToggleState(wantsMonitor,dontSendNotification);
        left.volume.setEnabled(!preview);
        if(preview)return;
        left.monitor.setTooltip(uiText("Pakai earphone. Menyalakan monitor juga memulai mikrofon.","Use headphones. Monitoring also starts the microphone."));
        left.rec.setEnabled((ready||state==Clip::Recording||state==Clip::Begin)&&state<Clip::PlayA);
        left.rec.setButtonText((state==Clip::Recording||state==Clip::Begin)?uiText("Hentikan tes ","Stop test ")+String(audio.clip.length.load()/100)+uiText(" dtk"," s"):uiText("Rekam tes 10 dtk","Record 10 s"));
        for(auto* b:{&left.a,&left.b}){
            b->setEnabled(state>=Clip::PlayA||(state==Clip::Ready&&monitorEndpoint.isNotEmpty()));
            b->setTooltip(uiText("Klik untuk putar; klik lagi untuk berhenti, atau pilih A/B.","Click to play; click again to stop, or switch A/B."));
        }
        left.a.setToggleState(state==Clip::PlayA,dontSendNotification);
        left.b.setToggleState(state==Clip::PlayB,dontSendNotification);
    }
    void selectBand(){
        auto v=cfg.bands[plot.band];band.setSelectedItemIndex(plot.band,dontSendNotification);
        hz.setValue(v.hz,dontSendNotification);db.setValue(v.gain,dontSendNotification);q.setValue(v.q,dontSendNotification);
        plot.repaint();
    }
    void publish(){pending=audio.io&&!audio.commands.push(cfg);}
    void adjust(){left.presets.setSelectedId(0,dontSendNotification);plot.rebuild();publish();}
    void refresh(){
        undo.setEnabled(!history.empty());bypass.setToggleState(cfg.bypass,dontSendNotification);
        for(auto* s:{&hz,&db,&q})s->setEnabled(cfg.active(Eq));
        selectBand();plot.rebuild();list.refresh(session,audio.rack);
    }
    void remember(){
        redoStack.clear();
        if(history.size()>=24)history.pop_front();
        history.push_back(session);undo.setEnabled(true);
    }
    void toggle(){remember();cfg.bypass=!cfg.bypass;refresh();publish();say(cfg.bypass?uiText("Bypass aktif | Suara asli","Bypass on | Raw microphone"):uiText("Rantai filter aktif","Filters active"));}
    bool keyPressed(const KeyPress& k)override{
        if(settingsOverlay&&settingsOverlay->isVisible()){
            if(k.getKeyCode()==KeyPress::escapeKey){settingsOverlay->setVisible(false);more.grabKeyboardFocus();return true;}
            return false;
        }
        if(preview||!k.getModifiers().isCtrlDown())return false;
        if(k.getKeyCode()==session.monitorKey){left.monitor.triggerClick();return true;}
        if(k.getKeyCode()==session.findKey){findFilter();return true;}
        switch(k.getKeyCode()){
            case 'Z':undoLast(k.getModifiers().isShiftDown());return true;
            case 'Y':undoLast(true);return true;
            case 'S':filePreset(true);return true;
            default:return false;
        }
    }
    void renameFilter(int id){
        auto* box=new AlertWindow(uiText("Ubah nama","Rename"),uiText("Kosongkan untuk memakai nama asli.","Leave blank to restore the original name."),MessageBoxIconType::NoIcon);
        box->addTextEditor("name",list.rows[id].on.getButtonText());
        box->getTextEditor("name")->setInputRestrictions(32);
        box->addButton(uiText("Simpan","Save"),1,KeyPress(KeyPress::returnKey));
        box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box,id](int ok){
            if(!p||!ok||p->cfg.index(id)<0)return;
            p->remember();p->session.labels[id]=box->getTextEditorContents("name").trim();p->refresh();p->adjust();
        }),true);
        box->getTextEditor("name")->grabKeyboardFocus();
    }
    void findFilter(){
        auto* box=new AlertWindow(uiText("Cari filter","Find filter"),uiText("Ketik nama filter untuk membuka barisnya.","Enter part of the filter name."),MessageBoxIconType::NoIcon,this);
        box->addTextEditor("query",{});box->addButton(uiText("Cari","Find"),1,KeyPress(KeyPress::returnKey));
        box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box](int ok){
            if(!ok||!p)return;
            auto q=box->getTextEditorContents("query").trim();if(q.isEmpty())return;
            for(int i=0;i<p->cfg.count;++i){
                auto& r=p->list.rows[p->cfg.order[i]];
                if(r.on.getButtonText().containsIgnoreCase(q)){
                    p->filters.setViewPosition(0,r.getY());r.on.grabKeyboardFocus();return;
                }
            }
            p->say(uiText("Filter tidak ditemukan","No matching filter"));
        }),true);
        box->getTextEditor("query")->setWantsKeyboardFocus(true);box->getTextEditor("query")->grabKeyboardFocus();
    }
    void undoLast(bool redo=false){
        auto& from=redo?redoStack:history;auto& to=redo?history:redoStack;
        if(from.empty())return;
        to.push_back(session);
        Session previous=std::move(from.back());from.pop_back();
        bool mismatch=false;
        for(int i=0;i<plugins;++i)if(previous.saved[i].uid!=session.saved[i].uid)mismatch=true;
        cfg=previous.cfg;session.labels=previous.labels;
        if(mismatch){audio.stop();for(int i=0;i<plugins;++i)
            if(previous.saved[i].uid!=session.saved[i].uid)audio.rack.slots[i].reset();
            session.saved=std::move(previous.saved);reopen();say(uiText("Untuk efek yang dilepas, pilih ulang berkas VST3.","Select the VST3 file again to restore this effect."));}
        refresh();adjust();
    }
    void removeFilter(int id) {
        int n=cfg.index(id);if(n<0)return;
        if(id>=Builtins){audio.stop();storePlugins();}
        remember();
        std::move(cfg.order.begin()+n+1,cfg.order.begin()+cfg.count,cfg.order.begin()+n);--cfg.count;session.labels[id].clear();
        if(id>=Builtins){audio.rack.slots[id-Builtins].reset();session.saved[id-Builtins]={};reopen();}
        refresh();adjust();
    }
    void addFilter(){
        PopupMenu menu;
        for(int i=0;i<KindCount;++i)menu.addItem(i+1,filterLabel(i),cfg.index(i)<0,cfg.index(i)>=0);
        menu.addSeparator();menu.addItem(30,uiText("Plugin VST3...","VST3 plugin..."));
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&add),[p=self()](int id){
            if(!p||!id)return;
            if(id==30){p->pluginMenu();return;}
            if(p->cfg.index(id-1)>=0||p->cfg.count>=Max)return;
            p->remember();
            int pos=p->cfg.index(Limit);
            if(pos<0||id-1==Limit)pos=p->cfg.count;
            for(int n=p->cfg.count;n>pos;--n)p->cfg.order[n]=p->cfg.order[n-1];
            p->cfg.order[pos]=id-1;++p->cfg.count;p->cfg.enabled[id-1]=true;
            p->refresh();p->adjust();p->filters.setViewPositionProportionately(0,1);
            if(p->cfg.active(Denoise)&&p->cfg.active(Speex))p->say(uiText("Dua peredam aktif; biasanya pilih salah satu.","Two suppressors active; usually choose just one."),true);
        });
    }
    void storePlugins(){
        for(int i=0;i<plugins;++i)if(audio.rack.slots[i].loaded()){
            MemoryBlock state;
            if(audio.rack.slots[i].state(state))session.saved[i].state=std::move(state);
            else say(uiText("State VST3 tidak dapat disimpan (timeout, proses gagal, atau batas 1 MiB).","VST3 state unavailable (timeout, worker failure, or 1 MiB limit)."),true);
        }
    }
    void editThreeBand(int id){
        auto* box=new AlertWindow(uiText("Equalizer tiga band","Three-band equalizer"),uiText("Low shelf 150 Hz • Mid 1 kHz • High shelf 6 kHz","Low shelf 150 Hz • Mid 1 kHz • High shelf 6 kHz"),MessageBoxIconType::NoIcon);
        auto g=cfg.eq3Gain[cfg.eq3Slot(id)];
        const char* keys[]={"low","mid","high"};
        for(int i=0;i<3;++i){box->addTextEditor(keys[i],String(g[i],1),String(keys[i])+" (dB: -15..15)");box->getTextEditor(keys[i])->setInputRestrictions(8,"0123456789.-");}
        box->addButton(uiText("Simpan","Save"),1,KeyPress(KeyPress::returnKey));
        box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box,id](int ok){
            if(!p||!ok||p->cfg.index(id)<0||p->cfg.kind(id)!=Eq3)return;
            std::array<float,3> values{};
            const char* keys[]={"low","mid","high"};
            for(int i=0;i<3;++i){auto s=box->getTextEditorContents(keys[i]);char* end=nullptr;const char* start=s.toRawUTF8();
                values[i]=std::strtof(start,&end);if(start==end||*end||!within(values[i],-15,15)){p->say(uiText("Nilai band tidak valid","Invalid band value"),true);return;}}
            p->remember();p->cfg.eq3Gain[p->cfg.eq3Slot(id)]=values;p->adjust();
        }),true);
    }
    void editAdvanced(int id){
        const int kind=cfg.kind(id);
        std::vector<int> fields;
        if(kind==Comp)fields={0,1,2};
        else if(kind==Gate)fields={3,4};
        else if(kind==Limit)fields={5};
        else if(kind==Expander)fields={6};
        else if(kind==RoomEcho)fields={7,8};
        else if(kind==Eq&&id>=KindCount){
            PopupMenu bands;auto a=cfg.advanced(id);
            for(int j=0;j<10;++j)bands.addItem(j+1,String(j+1)+" | "+String(a.bands[j].hz,0)+" Hz");
            bands.showMenuAsync(PopupMenu::Options(),[p=self(),id](int j){if(p&&j&&p->cfg.index(id)>=0)p->editDuplicateBand(id,j-1);});return;
        } else return;
        auto* box=new AlertWindow(uiText("Parameter filter","Filter parameters"),{},MessageBoxIconType::NoIcon);
        auto a=cfg.advanced(id);
        for(int i:fields){auto key=String(i);box->addTextEditor(key,String(a.values[i],2),String(session.english?advancedNames[i]:advancedNamesId[i])+" ("+String(advancedLo[i])+"–"+String(advancedHi[i])+")");box->getTextEditor(key)->setInputRestrictions(12,"0123456789.-");}
        box->addButton(uiText("Simpan","Save"),1,KeyPress(KeyPress::returnKey));box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box,id,kind,fields](int ok){
            if(!p||!ok||p->cfg.index(id)<0||p->cfg.kind(id)!=kind)return;
            auto a=p->cfg.advanced(id);
            for(int i:fields){auto v=box->getTextEditorContents(String(i));char* end=nullptr;const char* start=v.toRawUTF8();float n=std::strtof(start,&end);
                if(end==start||*end||!within(n,advancedLo[i],advancedHi[i])){p->say(uiText("Nilai tidak valid","Invalid value"),true);return;}a.values[i]=n;}
            p->remember();p->cfg.setAdvanced(id,a);p->adjust();
        }),true);
    }
    void editDuplicateBand(int id,int band){
        if(cfg.kind(id)!=Eq||id<KindCount||id>=Builtins||band<0||band>=10)return;
        auto b=cfg.advanced(id).bands[band];
        auto* box=new AlertWindow("EQ "+String(band+1),{},MessageBoxIconType::NoIcon);
        const char* keys[]={"Hz","dB","Q"};const float vals[]={b.hz,b.gain,b.q};
        for(int i=0;i<3;++i){box->addTextEditor(keys[i],String(vals[i],2),keys[i]);box->getTextEditor(keys[i])->setInputRestrictions(12,"0123456789.-");}
        box->addButton(uiText("Simpan","Save"),1,KeyPress(KeyPress::returnKey));box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box,id,band](int ok){
            if(!p||!ok||p->cfg.index(id)<0||p->cfg.kind(id)!=Eq)return;
            const char* keys[]={"Hz","dB","Q"};float vals[3]{};const float lo[]={20,-15,.2f},hi[]={20000,15,12};
            for(int i=0;i<3;++i){auto v=box->getTextEditorContents(keys[i]);char* end=nullptr;const char* start=v.toRawUTF8();vals[i]=std::strtof(start,&end);
                if(end==start||*end||!within(vals[i],lo[i],hi[i])){p->say(uiText("Nilai band tidak valid","Invalid band value"),true);return;}}
            auto a=p->cfg.advanced(id);a.bands[band]={vals[0],vals[1],vals[2]};p->remember();p->cfg.setAdvanced(id,a);p->adjust();
        }),true);
    }
    void mouseDown(const MouseEvent& e)override{
        if(!preview&&e.mods.isPopupMenu()){
            auto* row=e.originalComponent->findParentComponentOfClass<Row>();
            if(!row)row=dynamic_cast<Row*>(e.originalComponent);
            if(!row)return;
            int id=row->id;
            PopupMenu m;
            auto glyph=[this](int n)->std::unique_ptr<Drawable>{
                if(auto* look=dynamic_cast<Theme*>(&getLookAndFeel()))if(auto& shape=look->glyphs.shapes[n])return shape->createCopy();
                return {};
            };
            m.addSectionHeader(row->on.getButtonText());
            m.addItem(6,uiText("Ubah nama","Rename"),true,false,glyph(9));
            if(cfg.kind(id)==Eq3)m.addItem(8,uiText("Atur tiga band","Edit three bands"),true,false,glyph(9));
            const int kind=cfg.kind(id);
            if(kind==Comp||kind==Gate||kind==Limit||kind==Expander||kind==RoomEcho||(kind==Eq&&id>=KindCount))
                m.addItem(9,uiText("Parameter lanjutan","Advanced parameters"),true,false,glyph(3));
            m.addItem(7,uiText("Duplikat","Duplicate"),id<Builtins&&cfg.count<Max&&cfg.kind(id)!=Denoise&&cfg.kind(id)!=Speex,false,glyph(9));
            m.addItem(1,cfg.enabled[id]?uiText("Nonaktifkan","Disable"):uiText("Aktifkan","Enable"),row->on.isEnabled(),cfg.enabled[id],glyph(10));
            m.addItem(2,id<Builtins?uiText("Atur ulang nilai","Reset value"):uiText("Buka editor","Open editor"),true,false,glyph(11));
            m.addSeparator();m.addItem(3,uiText("Naikkan","Move up"),row->up.isEnabled(),false,glyph(0));m.addItem(4,uiText("Turunkan","Move down"),row->down.isEnabled(),false,glyph(1));
            m.addSeparator();m.addItem(5,uiText("Hapus filter","Remove filter"),true,false,glyph(2));
            m.showMenuAsync(PopupMenu::Options(),[p=self(),id](int action){
                if(!p||!action||p->cfg.index(id)<0)return;
                auto& r=p->list.rows[id];
                if(action==1)r.on.triggerClick();
                if(action==2){
                    if(id>=Builtins)r.editor.triggerClick();
                    else{p->remember();p->cfg.value[id]=ranges[p->cfg.kind(id)].initial;if(p->cfg.kind(id)==Eq3)p->cfg.eq3Gain[p->cfg.eq3Slot(id)]={};p->refresh();p->adjust();}
                }
                if(action==3||action==4)p->list.shift(id,action==3?-1:1);
                if(action==5)p->removeFilter(id);
                if(action==6)p->renameFilter(id);
                if(action==8)p->editThreeBand(id);
                if(action==9)p->editAdvanced(id);
                if(action==7){
                    p->remember();int d=p->cfg.duplicate(id);
                    if(d>=0){p->session.labels[d]=(r.on.getButtonText()+" 2").substring(0,32);p->refresh();p->adjust();}
                    else p->say(uiText("Slot duplikat penuh (3)","Duplicate slots full (3)"),true);
                }
            });return;
        }
        if(session.clicks&&audio.listen.enabled&&(dynamic_cast<Button*>(e.originalComponent)||dynamic_cast<Slider*>(e.originalComponent)))audio.listen.tick=true;
    }
    void obsMenu(){
        PopupMenu menu;
        menu.addItem(1,uiText("Filter asli OBS dan ReaPlugs...","Native OBS filters and ReaPlugs..."));
        menu.addItem(2,uiText("Impor setelan dari koleksi OBS...","Import OBS scene settings..."));
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&obs),[p=self()](int id){
            if(!p||!id)return;
            if(id==2){p->openObs();return;}
            auto script=executable().getSiblingFile("XandMe-OBS.lua");
            if(!script.existsAsFile()){p->say(uiText("Skrip pendamping tidak ditemukan. Gunakan pemasang versi " XM_VERSION ".","Companion script missing. Reinstall this version."),true);return;}
            script.revealToUser();
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Rantai asli OBS","Native OBS chain"),
                String(uiText("Di OBS, buka Alat > Skrip > + dan pilih XandMe-OBS.lua dari folder yang terbuka.\n\n","In OBS choose Tools > Scripts > + and select XandMe-OBS.lua from the folder shown.\n\n"))
                + uiText("Pilih sumber mikrofon fisik tanpa filter. Tekan Pasang rantai + VST 2.x. Buka Filter OBS, pilih ReaComp di XM 05b dan tekan Open Plugin Interface.\n\n","Choose an unfiltered mic. Add the native chain and VST2 slot. Open OBS Filters, choose ReaComp in XM 05b and click Open Plugin Interface.\n\n")
                + uiText("Gunakan satu jalur audio. Hentikan audio XandMe saat memakai rantai asli di OBS. Editor VST2 berjalan di OBS.","Use one audio path. Stop XandMe audio while using the native OBS chain. The VST2 editor runs in OBS."),
                uiText("Mengerti","Got it"),p.getComponent());
        });
    }
    void openObs(){
        const auto scenes=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("obs-studio/basic/scenes");
        chooser=std::make_unique<FileChooser>(uiText("Pilih koleksi adegan OBS","Select OBS scene collection"),scenes,"*.json");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[p=self()](const FileChooser& fc){
            File file=fc.getResult();if(!p||file==File{})return;
            if(!file.hasFileExtension("json")||!file.existsAsFile()||file.getSize()>8*1024*1024){
                p->say(uiText("Koleksi OBS tidak valid. Maksimal 8 MiB.","Invalid OBS collection. Limit 8 MiB."),true);return;
            }
            auto data=file.loadFileAsString();
            auto names=ObsPreset::sourceNames(data);
            if(names.isEmpty()){p->say(uiText("Tidak ada sumber mikrofon OBS aktif.","No active OBS microphone source."),true);return;}
            if(names.size()==1){p->applyObs(data,0);return;}
            PopupMenu menu;menu.addSectionHeader(uiText("Pilih sumber mikrofon OBS","Choose OBS microphone source"));
            for(int i=0;i<names.size();++i)menu.addItem(i+1,String(i+1)+". "+names[i]);
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&p->obs),[p,data](int choice){
                if(p&&choice>0)p->applyObs(data,choice-1);
            });
        });
    }
    void applyObs(const String& data,int sourceIndex){
        ObsPreset result;
        if(!result.parse(data,sourceIndex)){
            say(uiText("Sumber ini tidak memiliki filter yang valid.","This source does not have valid filters."),true);return;
        }
        if(result.effects.isEmpty()){
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Filter OBS","OBS filters"),result.details(false),uiText("Tutup","Close"),this);return;
        }
        AlertWindow::showOkCancelBox(MessageBoxIconType::InfoIcon,uiText("Filter mic dari OBS","OBS microphone filters"),result.details(),
            uiText("Terapkan","Apply"),uiText("Batal","Cancel"),this,ModalCallbackFunction::create([p=self(),next=result.cfg](int answer){
                if(!p||answer!=1)return;
                p->audio.stop();p->storePlugins();p->remember();
                for(auto& slot:p->audio.rack.slots)slot.reset();
                p->session.saved={};p->session.labels={};p->cfg=next;p->refresh();p->adjust();p->reopen();
                if(!p->wantsAudio||p->audio.io)p->say(uiText("Filter OBS diterapkan. Periksa suara dengan tes A/B.","OBS settings applied. Check the A/B comparison."));
            }));
    }
    static File presetDirectory(){
        // User-owned files survive uninstall and are never stored inside AppData.
        return File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("XandMe Presets");
    }
    void reloadPresets(File selectedFile={},File folder=presetDirectory()){
        int previous=left.presets.getSelectedId();
        if(selectedFile==File{}&&previous>=100&&previous-100<int(customPresets.size()))selectedFile=customPresets[previous-100];
        customPresets.clear();
        if(folder.isDirectory())for(const auto& item:RangedDirectoryIterator(folder,false,"*.xmeq",File::findFiles)){
            if(customPresets.size()>=128)break;
            auto file=item.getFile();
            if(file.getSize()>0&&file.getSize()<=12*1024*1024)customPresets.push_back(file);
        }
        std::sort(customPresets.begin(),customPresets.end(),[](const File& a,const File& b){return a.getFileName()<b.getFileName();});
        left.presets.clear(dontSendNotification);
        left.presets.addItemList(Left::factoryNames(),1);
        if(!customPresets.empty())left.presets.addSectionHeading(uiText("Preset kustom","Custom presets"));
        int selection=previous>0&&previous<=presetCount?previous:0;
        for(int i=0;i<int(customPresets.size());++i){
            left.presets.addItem(customPresets[i].getFileNameWithoutExtension(),100+i);
            if(customPresets[i]==selectedFile)selection=100+i;
        }
        left.presets.setSelectedId(selection,dontSendNotification);
    }
    bool loadPreset(const File& f,int selected=0){
        Session next=session;
        if(!next.load(f,false)){
            left.presets.setSelectedId(0,dontSendNotification);
            say(uiText("Format preset tidak valid. Pilih file .xmeq lain.","Invalid preset. Select another .xmeq file."),true);return false;
        }
        audio.stop();storePlugins();remember();
        for(auto& slot:audio.rack.slots)slot.reset();
        session=std::move(next);refresh();adjust();reopen();
        left.presets.setSelectedId(selected,dontSendNotification);
        say(hasVst()?uiText("Preset dibuka. Pilih ulang VST3 tepercaya untuk memulihkan setelannya.","Preset opened. Reselect trusted VST3 files to restore settings."):uiText("Preset dibuka | ","Preset opened | ")+f.getFileName());
        return true;
    }
    void filePreset(bool save) {
        auto folder=presetDirectory();
        if(save&&!folder.createDirectory().wasOk())folder=File::getSpecialLocation(File::userDocumentsDirectory);
        if(!folder.isDirectory())folder=File::getSpecialLocation(File::userDocumentsDirectory);
        chooser=std::make_unique<FileChooser>(save?uiText("Simpan atau ekspor preset","Save or export preset"):uiText("Impor preset","Import preset"),
            save?folder.getChildFile("Suara.xmeq"):folder,"*.xmeq");
        int flags=FileBrowserComponent::canSelectFiles|(save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode);
        chooser->launchAsync(flags,[p=self(),save](const FileChooser& fc){
            auto f=fc.getResult();if(!p||f==File{})return;
            if(save){
                if(!f.hasFileExtension("xmeq")){
                    f=f.withFileExtension("xmeq");
                    if(f.exists()){p->say(uiText("Nama preset sudah dipakai. Pilih nama lain.","Preset name in use. Choose another name."),true);return;}
                }
                bool active=p->hasVst();
                if(active){p->audio.stop();p->storePlugins();p->reopen();}
                if(p->session.save(f,false)){
                    p->reloadPresets(f);p->say(uiText("Preset tersimpan | ","Preset saved | ")+f.getFileName());
                }
                else p->say(uiText("Gagal menyimpan. Pilih folder dokumen pribadi.","Could not save. Choose your Documents folder."),true);
            }else{
                if(p->loadPreset(f))p->reloadPresets(f);
            }
        });
    }
    bool hasVst()const{for(int i=Builtins;i<Max;++i)if(cfg.index(i)>=0)return true;return false;}
    void pluginMenu(){
        PopupMenu m;
        if(scanning)m.addItem(3,uiText("Batalkan pemindaian","Cancel scan"));
        else{
            m.addSectionHeader(uiText("Hanya pilih VST3 tepercaya","Choose trusted VST3 effects only"));
            m.addItem(1,uiText("Pilih berkas .vst3...","Select .vst3 file..."));m.addItem(2,uiText("Pindai folder atau bundel...","Scan folder or bundle..."));
            for(int i=0;i<int(scan.found.size());++i)m.addItem(i+10,scan.found[i].name+" | "+scan.found[i].manufacturerName);
        }
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&vst),[p=self()](int id){
            if(!p)return;
            if(!id){if(!p->scanning)p->restoreSlot=-1;return;}
            if(id==3){p->scan.cancel();p->scanning=false;p->restoreSlot=-1;p->say(uiText("Pemindaian dibatalkan","Scan cancelled"));}
            else if(id<=2)p->choosePlugin(id==2,-1);
            else if(id-10<int(p->scan.found.size()))p->activate(p->scan.found[id-10]);
        });
    }
    void recallPlugin(int id){
        if(scanning||id<Builtins||id>=Max)return;
        const auto path=session.saved[id-Builtins].localPath;
        if(path.isNotEmpty()&&candidate(File(path))){
            restoreSlot=id;scan.start(File(path));scanning=true;
            say(uiText("Memeriksa ulang plugin lokal tepercaya...","Rechecking trusted local plugin..."));
        }else choosePlugin(false,id);
    }
    void choosePlugin(bool dir,int restore){
        if(scanning)return;
        chooser=std::make_unique<FileChooser>(uiText("Pilih VST3 tepercaya. Plugin berjalan dengan akses akunmu.","Only load trusted plugins. They run with your account privileges."),
            File::getSpecialLocation(File::globalApplicationsDirectory).getChildFile("Common Files/VST3"),dir?"*":"*.vst3");
        chooser->launchAsync(FileBrowserComponent::openMode|(dir?FileBrowserComponent::canSelectDirectories:FileBrowserComponent::canSelectFiles),
            [p=self(),restore](const FileChooser& fc){
                if(!p||fc.getResult()==File{})return;
                p->restoreSlot=restore;
                p->scan.start(fc.getResult());p->scanning=true;p->say(uiText("Memindai VST3 di proses terpisah...","Scanning VST3 in a separate process..."));
            });
    }
    void activate(const PluginDescription& d) {
        int target=restoreSlot;restoreSlot=-1;
        if(target>=0&&(target<Builtins||target>=Max||cfg.index(target)<0)){say(uiText("Slot filter sudah dihapus.","Filter slot was removed."),true);return;}
        if(target<0) for(int id=Builtins;id<Max;++id)
            if(!audio.rack.slots[id-Builtins].loaded()&&session.saved[id-Builtins].uid==d.createIdentifierString()){target=id;break;}
        if(target<0)for(int id=Builtins;id<Max;++id)if(cfg.index(id)<0){target=id;break;}
        if(target<0){say(uiText("Maksimal enam efek VST3. Hapus salah satu dulu.","Six VST3 effects maximum. Remove one first."),true);return;}
        int i=target-Builtins;auto& s=session.saved[i];auto& slot=audio.rack.slots[i];
        if(s.uid.isNotEmpty()&&s.uid!=d.createIdentifierString()){say(uiText("ID plugin tidak cocok dengan preset.","Plugin ID does not match the preset."),true);return;}
        audio.stop();
        auto error=slot.load(audio.rack.formats,d,s.state);
        if(error.isNotEmpty()){reopen();say(error,true);return;}
        remember();
        s.uid=d.createIdentifierString();s.name=d.name;s.localPath=d.fileOrIdentifier;
        if(cfg.index(target)<0){int at=cfg.index(Limit);if(at<0)at=cfg.count;for(int n=cfg.count;n>at;--n)cfg.order[n]=cfg.order[n-1];cfg.order[at]=target;++cfg.count;cfg.enabled[target]=true;}
        refresh();adjust();reopen();filters.setViewPositionProportionately(0,1);say(d.name+uiText(" dimuat"," loaded"));
    }
    // Native settings overlay: no web runtime, background thread, or animation timer.
    struct SettingsSurface final : Component {
        Panel& p;
        std::array<TextButton,6> tabs;
        TextButton close{uiText("Kembali","Back")};
        OwnedArray<Label> labels;
        OwnedArray<Component> fields;
        int page=0;
        explicit SettingsSurface(Panel& owner):p(owner){
            const char* names[]={uiText("Umum","General"),uiText("Tampilan","Appearance"),"Audio",uiText("Plugin","Plugins"),uiText("Pintasan","Shortcuts"),uiText("Diagnostik","Diagnostics")};
            for(int i=0;i<6;++i){auto& b=tabs[i];b.setButtonText(names[i]);b.setComponentID("pref-tab-"+String(i));b.setRadioGroupId(93);b.setClickingTogglesState(true);
                b.onClick=[this,i]{showPage(i);if(!p.preview&&p.audio.visible.load()&&p.session.motion==0&&motionEnabled()){p.settingsFade=Time::getMillisecondCounterHiRes();setAlpha(.7f);p.startTimer(16);}};addAndMakeVisible(b);}
            close.onClick=[this]{setVisible(false);p.settingsFade=-1;setAlpha(1);p.more.grabKeyboardFocus();};addAndMakeVisible(close);
            showPage(0);
        }
        void label(String name){
            auto* l=labels.add(new Label);l->setText(name,dontSendNotification);l->setFont(font(14));addAndMakeVisible(l);
        }
        void toggle(String name,bool value,std::function<void(bool)> setter){
            label(name);auto* b=new ToggleButton(String{});fields.add(b);addAndMakeVisible(b);
            b->setToggleState(value,dontSendNotification);b->onClick=[b,setter]{setter(b->getToggleState());};
        }
        void choice(String name,StringArray values,int selected,std::function<void(int)> setter){
            label(name);auto* b=new ComboBox;fields.add(b);addAndMakeVisible(b);b->setTitle(name);
            b->addItemList(values,1);b->setSelectedItemIndex(selected,dontSendNotification);
            b->onChange=[b,setter]{if(b->getSelectedItemIndex()>=0)setter(b->getSelectedItemIndex());};
        }
        void action(String name,String button,std::function<void()> fn){
            label(name);auto* b=new TextButton(button);fields.add(b);addAndMakeVisible(b);b->onClick=std::move(fn);
        }
        void showPage(int index){
            page=index;labels.clear();fields.clear();
            for(int i=0;i<6;++i)tabs[i].setToggleState(i==page,dontSendNotification);
            if(page==0){
                choice(uiText("Bahasa (terapkan setelah buka ulang)","Language (applied on restart)"),{"Bahasa Indonesia","English"},p.session.english?1:0,[this](int v){p.session.english=v==1;});
                toggle(uiText("Tutup X ke tray","Close X to tray"),p.session.closeToTray,[this](bool v){p.session.closeToTray=v;});
                toggle(uiText("Jalankan saat masuk Windows","Start at Windows sign-in"),autostart(),[this](bool v){
                    if(!setAutostart(v))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,uiText("Startup gagal","Startup failed"),uiText("Windows menolak perubahan.","Windows rejected the change."));});
                action(uiText("Preset kustom","Custom presets"),uiText("Buka folder","Open folder"),[]{auto f=presetDirectory();if(f.createDirectory().wasOk())f.revealToUser();});
                action(uiText("Daftar preset","Preset list"),uiText("Segarkan","Refresh"),[this]{p.reloadPresets();});
            }else if(page==1){
                choice(uiText("Tema","Theme"),{uiText("Gelap","Dark"),uiText("Terang","Light"),uiText("Sistem","System")},p.session.followSystem?2:p.session.light?1:0,
                    [this](int v){p.session.followSystem=v==2;p.setTheme(v==2?!Desktop::getInstance().isDarkModeActive():v==1);sendLookAndFeelChange();repaint();});
                choice(uiText("Gerakan dan meter","Motion and meters"),{"Premium",uiText("Seimbang","Balanced"),uiText("Hemat","Performance")},p.session.motion,[this](int v){p.session.motion=v;p.motionChanged();});
                toggle(uiText("Pendamping meter","Meter companion"),p.session.pet,[this](bool v){p.meters.pet=p.session.pet=v;p.meters.repaint();});
                toggle(uiText("Bunyi UI hanya di monitor","UI sound in monitor only"),p.session.clicks,[this](bool v){p.session.clicks=v;});
            }else if(page==2){
                choice(uiText("Sinyal monitor","Monitor signal"),{uiText("Hasil filter","Processed"),uiText("Asli","Raw")},p.session.rawMonitor?1:0,[this](int v){p.setRawMonitor(v==1);});
                label(uiText("Volume monitor","Monitor volume"));auto* s=new Slider;fields.add(s);addAndMakeVisible(s);
                setup(*s,uiText("Volume monitor","Monitor volume"),0,100,1," %");s->setValue(p.session.monitorVolume,dontSendNotification);
                s->onValueChange=[this,s]{p.left.volume.setValue(s->getValue(),sendNotificationSync);};
                action(uiText("Perangkat audio","Audio devices"),uiText("Segarkan","Refresh"),[this]{p.devices();p.reopen();});
                action(uiText("Parameter filter lanjutan","Advanced filter parameters"),uiText("Buka","Open"),[this]{setVisible(false);p.advancedSettings();});
            }else if(page==3){
                action("VST3",uiText("Kelola plugin","Manage plugins"),[this]{setVisible(false);p.pluginMenu();});
                action("RVC Realtime VST3",uiText("Panduan resmi","Official guide"),[]{URL("https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI/blob/main/RVCRealtimeVST/README.en.md").launchInDefaultBrowser();});
                action(uiText("RVC (runtime/model eksternal)","RVC (external runtime/model)"),uiText("Pilih VST3","Select VST3"),[this]{setVisible(false);p.choosePlugin(false,-1);});
                action(uiText("Paket RVC resmi","Official RVC package"),uiText("Rilis","Releases"),[]{URL("https://github.com/RVC-Project/Retrieval-based-Voice-Conversion-WebUI/releases").launchInDefaultBrowser();});
                action("OBS Studio / ReaPlugs",uiText("Buka opsi OBS","Open OBS options"),[this]{setVisible(false);p.obsMenu();});
            }else if(page==4){
                StringArray keys;for(int k='A';k<='Z';++k)keys.add("Ctrl+Alt+"+String::charToString(juce_wchar(k)));
                choice("Bypass",keys,p.session.bypassKey-'A',[this](int v){
                    if(p.bindBypass&&p.bindBypass(v+'A')){p.session.bypassKey=v+'A';p.bypass.setTooltip("Bypass | Ctrl+Alt+"+String::charToString(juce_wchar(p.session.bypassKey)));}
                    else AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,uiText("Pintasan tidak tersedia","Shortcut unavailable"),uiText("Pintasan tidak berubah. Pilih tombol lain.","Shortcut unchanged. Choose another key."));});
                choice(uiText("Dengar","Listen"),{"Ctrl+M","Ctrl+L","Ctrl+J"},p.session.monitorKey=='M'?0:p.session.monitorKey=='L'?1:2,[this](int v){p.session.monitorKey="MLJ"[v];});
                choice(uiText("Cari filter","Find filter"),{"Ctrl+K","Ctrl+F","Ctrl+G"},p.session.findKey=='K'?0:p.session.findKey=='F'?1:2,[this](int v){p.session.findKey="KFG"[v];});
                action("Ctrl+Z / Ctrl+Y",uiText("Ulangi perubahan","Redo change"),[this]{p.undoLast(true);});
            }else{
                action(uiText("CPU, RAM dan latensi","CPU, RAM and latency"),uiText("Lihat statistik","View diagnostics"),[this]{p.stats();});
                action(uiText("Perangkat dan endpoint","Devices and endpoints"),uiText("Segarkan","Refresh"),[this]{p.devices();});
                action(uiText("Jendela","Window"),uiText("Simpan ke tray","Hide to tray"),[this]{setVisible(false);if(p.hide)p.hide();});
                action(uiText("Aplikasi","Application"),uiText("Keluar","Exit"),[this]{if(p.exit)p.exit();});
            }
            resized();repaint();
        }
        void paint(Graphics& g)override{
            g.fillAll(colour::base);glass(g,getLocalBounds().toFloat().reduced(12),colour::rail,16);
            title(g,{28,17,getWidth()-150,34},uiText("Pengaturan","Settings"),23,true);
            g.setColour(colour::line.withAlpha(.22f));g.drawHorizontalLine(58,28.f,float(getWidth()-28));
            g.drawVerticalLine(186,70.f,float(getHeight()-24));
            title(g,{207,74,getWidth()-240,28},tabs[page].getButtonText(),19,true);
        }
        void resized()override{
            close.setBounds(getWidth()-126,20,94,30);
            for(int i=0;i<6;++i)tabs[i].setBounds(28,76+i*39,140,33);
            int w=getWidth()-232;
            for(int i=0;i<labels.size();++i){
                int y=110+i*43;labels[i]->setBounds(207,y,std::max(140,w/2),34);
                fields[i]->setBounds(213+w/2,y+2,w/2-9,30);
            }
        }
    };
    void settings(){
        if(!settingsOverlay){settingsOverlay=std::make_unique<SettingsSurface>(*this);addChildComponent(*settingsOverlay);}
        auto& view=static_cast<SettingsSurface&>(*settingsOverlay);view.showPage(view.page);
        view.setBounds(getLocalBounds());view.setVisible(true);view.toFront(true);
        if(!preview&&audio.visible.load()&&session.motion!=2&&motionEnabled()){settingsFade=Time::getMillisecondCounterHiRes();view.setAlpha(.7f);startTimer(16);}else view.setAlpha(1);
    }
    void advancedSettings(){
        PopupMenu m,rat,attack,rel,language;
        language.addItem(14,"Bahasa Indonesia",true,!session.english);language.addItem(15,"English",true,session.english);
        m.addSubMenu("Bahasa / Language",language);
        m.addItem(8,uiText("Ikuti tema Windows","Follow Windows theme"),true,session.followSystem);
        PopupMenu speed;
        speed.addItem(9,"Premium",true,session.motion==0);speed.addItem(10,uiText("Seimbang","Balanced"),true,session.motion==1);speed.addItem(11,uiText("Hemat","Performance"),true,session.motion==2);
        m.addSubMenu(uiText("Animasi dan meter","Motion and meters"),speed);
        m.addItem(12,uiText("Ulangi   Ctrl+Y","Redo   Ctrl+Y"),!redoStack.empty());
        m.addItem(13,String(uiText("Cari filter   Ctrl+","Find filter   Ctrl+"))+String::charToString(juce_wchar(session.findKey)));
        PopupMenu shortcuts,monitorKeys,findKeys,bypassKeys;
        for(int i:{'M','L','J'})monitorKeys.addItem(8000+i,"Ctrl+"+String::charToString(juce_wchar(i)),true,i==session.monitorKey);
        for(int i:{'K','F','G'})findKeys.addItem(8100+i,"Ctrl+"+String::charToString(juce_wchar(i)),true,i==session.findKey);
        for(int i='A';i<='Z';++i)bypassKeys.addItem(9000+i,"Ctrl+Alt+"+String::charToString(juce_wchar(i)),true,i==session.bypassKey);
        shortcuts.addSubMenu("Bypass",bypassKeys);
        shortcuts.addSubMenu(uiText("Dengar","Listen"),monitorKeys);shortcuts.addSubMenu(uiText("Cari filter","Find filter"),findKeys);
        m.addSubMenu(uiText("Pintasan","Shortcuts"),shortcuts);
        m.addItem(16,uiText("Tutup ke tray (X)","Close to tray (X)"),true,session.closeToTray);
        m.addItem(17,uiText("Buka folder preset kustom","Open custom preset folder"));
        m.addItem(18,uiText("Segarkan daftar preset","Refresh preset list"));
        m.addItem(6,uiText("Kucing di meter suara","Meter cat"),true,session.pet);
        m.addItem(7,uiText("Bunyi klik saat monitor aktif","Click sound while monitoring"),true,session.clicks);
        m.addSectionHeader(uiText("Kompresor","Compressor"));
        for(int i:{1,2,3,4,6,8,12})rat.addItem(100+i,String(i)+" : 1",true,cfg.ratio==i);
        for(int i:{1,3,5,10,20,50,100})attack.addItem(200+i,String(i)+" ms",true,cfg.attack==i);
        for(int i:{20,50,80,130,200,350,500,1000})rel.addItem(500+i,String(i)+" ms",true,cfg.release==i);
        m.addSubMenu(uiText("Rasio","Ratio"),rat);m.addSubMenu(uiText("Waktu serang","Attack"),attack);m.addSubMenu(uiText("Waktu lepas","Release"),rel);
        auto options=[&](String label,int baseValue,std::initializer_list<int> values,float current,String unit){
            PopupMenu entries;
            for(int value:values)entries.addItem(baseValue+value,String(value)+unit,true,current==value);
            m.addSubMenu(label,entries);
        };
        m.addSectionHeader(uiText("Filter suara","Audio filters"));
        options(uiText("Gate | Tahan","Gate | Hold"),2000,{0,40,80,120,180,250,350,500},cfg.gateHold," ms");
        options(uiText("Gate | Waktu lepas","Gate | Release"),3000,{10,50,80,110,150,250,400,800},cfg.gateRelease," ms");
        options(uiText("Limiter | Waktu lepas","Limiter | Release"),4000,{5,20,40,60,70,100,200,500},cfg.limitRelease," ms");
        options(uiText("Expander | Rasio","Expander | Ratio"),5000,{1,2,3,4,6,8},cfg.expandRatio," : 1");
        options(uiText("Echo | Jeda","Echo | Delay"),6000,{40,80,120,145,180,220,280,350},cfg.echoDelay," ms");
        options(uiText("Echo | Pengulangan","Echo | Feedback"),7000,{0,10,20,30,40,50,65},cfg.echoFeedback," %");
        m.addSeparator();m.addItem(1,uiText("Jalankan saat masuk Windows","Start at Windows sign-in"),true,autostart());
        m.addItem(2,uiText("Segarkan perangkat","Refresh devices"));m.addItem(3,uiText("Statistik audio","Audio diagnostics"));m.addItem(4,uiText("Simpan ke tray","Hide to tray"));m.addItem(5,uiText("Keluar","Exit"));
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&more),[p=self()](int v){
            if(!p||!v)return;
            if(v==1){if(!setAutostart(!autostart()))p->say(uiText("Windows menolak pengaturan startup","Windows rejected the startup change"),true);}
            else if(v==2){p->devices();p->reopen();}
            else if(v>=9000){
                if(p->bindBypass&&p->bindBypass(v-9000)){p->session.bypassKey=v-9000;p->bypass.setTooltip("Bypass | Ctrl+Alt+"+String::charToString(juce_wchar(p->session.bypassKey)));p->say(uiText("Pintasan bypass diperbarui","Bypass shortcut updated"));}
                else p->say(uiText("Pintasan digunakan aplikasi lain. Pilih tombol lain.","Shortcut is already in use. Choose another key."),true);
            }
            else if(v>=8100)p->session.findKey=v-8100;
            else if(v>=8000)p->session.monitorKey=v-8000;
            else if(v==8){p->session.followSystem=!p->session.followSystem;if(p->session.followSystem)p->setTheme(!Desktop::getInstance().isDarkModeActive());}
            else if(v>=9&&v<=11){p->session.motion=v-9;p->motionChanged();p->entrance();}
            else if(v==12)p->undoLast(true);
            else if(v==13)p->findFilter();
            else if(v==14||v==15){
                p->session.english=v==15;
                p->say(p->session.english?"Close and reopen XandMe to apply English.":"Tutup dan buka XandMe untuk memakai bahasa Indonesia.");
            }
            else if(v==16)p->session.closeToTray=!p->session.closeToTray;
            else if(v==17){auto folder=presetDirectory();if(folder.createDirectory().wasOk())folder.revealToUser();else p->say(uiText("Folder preset tidak dapat dibuat","Could not create preset folder"),true);}
            else if(v==18)p->reloadPresets();
            else if(v==6){p->meters.pet=p->session.pet=!p->session.pet;p->meters.repaint();}
            else if(v==7)p->session.clicks=!p->session.clicks;
            else if(v==3)p->stats();
            else if(v==4){if(p->hide)p->hide();}
            else if(v==5){if(p->exit)p->exit();}
            else{
                p->remember();
                if(v>=7000)p->cfg.echoFeedback=float(v-7000);
                else if(v>=6000)p->cfg.echoDelay=float(v-6000);
                else if(v>=5000)p->cfg.expandRatio=float(v-5000);
                else if(v>=4000)p->cfg.limitRelease=float(v-4000);
                else if(v>=3000)p->cfg.gateRelease=float(v-3000);
                else if(v>=2000)p->cfg.gateHold=float(v-2000);
                else if(v>=500)p->cfg.release=float(v-500);
                else if(v>=200)p->cfg.attack=float(v-200);else p->cfg.ratio=float(v-100);
                p->adjust();
            }
        });
    }
    double cpu0=processCPU(),wall0=Time::getMillisecondCounterHiRes();
    double cpu()const {return (processCPU()-cpu0)*100000.0/(std::max(1.,Time::getMillisecondCounterHiRes()-wall0)*std::max(1,SystemStats::getNumCpus()));}
    void stats(){
        String text=uiText("CPU proses sejak dibuka   ","Process CPU since launch   ")+String(cpu(),2)+uiText(" %\nRAM saat ini   "," %\nCurrent RAM   ")+String(memoryMB(),1)+" MB\n";
        if(auto* d=audio.io.get()){
            int xruns=d->getXRunCount();
            text+=uiText("Blok   ","Blocks   ")+String(audio.blocks.load())+uiText("\nBlok >= 10 ms   ","\nBlocks >= 10 ms   ")+String(audio.late.load())+
                uiText("\nXRun masukan   ","\nInput xruns   ")+(xruns<0?String("N/A"):String(xruns))+
                uiText("\nPerangkat   ","\nDevice   ")+String(int(d->getCurrentSampleRate()))+" Hz\nBuffer   "+String(d->getCurrentBufferSizeSamples())+uiText(" sampel\nLatensi input / output dari driver   "," samples\nDriver input / output latency   ")+
                String(d->getInputLatencyInSamples()*1000./d->getCurrentSampleRate(),1)+" / "+String(d->getOutputLatencyInSamples()*1000./d->getCurrentSampleRate(),1)+" ms";
        }else text+=uiText("Audio tidak aktif.","Audio inactive.");
        text+=uiText("\nMonitor: buffer kosong / penuh / dibuang   ","\nMonitor: underflow / overflow / discarded   ")+String(audio.listen.starved.load())+" / "+String(audio.listen.overflow.load())+" / "+String(audio.listen.discarded.load());
        unsigned workerLate=0,activePlugins=0;uint64_t pluginSamples=0;for(int i=0;i<plugins;++i)if(audio.rack.slots[i].loaded()){workerLate+=audio.rack.slots[i].missed.load();if(cfg.active(Builtins+i)){++activePlugins;pluginSamples+=audio.rack.slots[i].latencySamples();}}
        text+=uiText("\nVST3: fallback kering   ","\nVST3: dry fallback   ")+String(workerLate)+uiText(" blok | tambahan pipeline "," blocks | pipeline delay ")+String(10*activePlugins)+" ms"+uiText(" | latensi yang dilaporkan plugin "," | plugin-reported latency ")+String(pluginSamples*1000.0/rate,1)+" ms";
        text+=String(uiText("\n\nAngka driver belum mencakup DSP, plugin, atau VB-CABLE.\nCtrl+Alt+","\n\nDriver values exclude DSP, plugins and VB-CABLE.\nCtrl+Alt+"))+String::charToString(juce_wchar(session.bypassKey))+"   "+String(keyOK?uiText("Terdaftar","Registered"):uiText("Tidak tersedia","Unavailable"));
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Statistik audio","Audio diagnostics"),text,uiText("Tutup","Close"),this);
    }
    void timerCallback() override {
        if(stopping()){if(exit)exit();return;}
        if(scanning&&scan.tick()){
            scanning=false;
            if(scan.found.empty()){restoreSlot=-1;say(uiText("Tidak ada efek VST3 yang dapat digunakan. Periksa file dan arsitektur x64.","No usable VST3 effects. Check the file and x64 architecture."),true);}
            else {say(String((int)scan.found.size())+uiText(" efek ditemukan | "," effects found | ")+String(scan.failed)+uiText(" gagal"," failed"));pluginMenu();}
        }
        if(pending)publish();
        auto now=Time::getMillisecondCounterHiRes();
        if(!preview){
            if(settingsFade>=0){
                const float t=std::clamp(float((now-settingsFade)/160.),0.f,1.f);
                if(settingsOverlay){if(audio.visible.load()&&settingsOverlay->isVisible())settingsOverlay->setAlpha(.7f+.3f*(1.f-(1.f-t)*(1.f-t)));else settingsOverlay->setAlpha(1);}
                if(t>=1||!audio.visible.load())settingsFade=-1;
            }
            if(animation>=0){
                const bool visible=audio.visible.load();
                const double elapsed=visible?now-animation:260.;
                const bool premium=session.motion==0;
                plot.reveal=MotionCurve::ease(elapsed,190.);
                if(premium||!visible){
                    sidebar.setAlpha(MotionCurve::alpha(elapsed,0.));
                    filters.setAlpha(MotionCurve::alpha(elapsed,42.));
                    start.setAlpha(MotionCurve::alpha(elapsed,84.));
                }
                if(elapsed>=(premium?244.:190.)){
                    animation=-1;sidebar.setAlpha(1);filters.setAlpha(1);start.setAlpha(1);
                }
                if(visible)plot.repaint();
            }
            const int period=animation>=0||settingsFade>=0?16:scanning||(audio.io&&audio.visible.load())?(session.motion==0?33:session.motion==1?50:100):320;
            if(period!=getTimerInterval())startTimer(period);
        }
        const bool periodic=now-lastCheck>=2000;
        if(periodic||listChanged){
            if(periodic)lastCheck=now;
            bool lost=wantsAudio&&(!audio.io||audio.bad.load()||!audio.io->isPlaying()||(periodic&&audio.blocks.load()==checkpoint));
            bool refreshList=listChanged||lost;
            if(periodic)checkpoint=audio.blocks.load();
            if(refreshList||resolveMonitor()!=monitorEndpoint)devices();
            if(session.followSystem&&session.light==Desktop::getInstance().isDarkModeActive())setTheme(!session.light);
            bool cableDefault=false;
            if(audio.type&&wantsAudio&&!session.directMic&&session.cable.isNotEmpty()&&audio.io){
                auto outs=audio.type->getDeviceNames(false);int n=audio.type->getDefaultDeviceIndex(false);
                cableDefault=n>=0&&n<outs.size()&&outs[n]==session.cable;
            }
            if(cableDefault){wantsAudio=false;reopen();say(uiText("Audio dihentikan. Ubah output Windows dari kabel ke speaker atau headphone.","Audio stopped. Switch Windows playback from the cable to speakers or headphones."),true);}
            else if(lost||(wantsAudio&&(!audio.type||!audio.type->getDeviceNames(true).contains(session.mic)||
                chosenName(session.mic,session.micId,true).isEmpty()||
                audio.mic!=chosenName(session.mic,session.micId,true)||
                (!session.directMic&&(session.cable.isNotEmpty()||session.cableId.isNotEmpty())&&(chosenName(session.cable,session.cableId,false).isEmpty()||audio.cable!=chosenName(session.cable,session.cableId,false))))))reopen();
            if(audio.listen.error){
                audio.listen.enabled=false;audio.listen.flush=true;
                Stream::closeDevice(audio.monitor);audio.listen.error=false;
                if(audio.clip.state>=Clip::PlayA)audio.clip.state=Clip::Ready;
                say(uiText("Monitor terputus. Menunggu perangkat terpilih.","Monitor disconnected. Waiting for selected device."),true);
            }
            if(wantsAudio&&wantsMonitor&&audio.io&&!audio.listen.enabled&&monitorEndpoint.isNotEmpty())syncMonitor();
            activity();
            for(auto& slot:audio.rack.slots){slot.poll();if(slot.failed)say(uiText("Worker VST3 gagal; suara asli diteruskan. Muat ulang atau hapus plugin.","VST3 worker failed. Dry fallback is active; reload or remove the plugin."),true);}
        }
        if(!audio.visible.load()||(!preview&&!audio.io))return;
        if(++ticks>=4){activity();ticks=0;}
        plot.update(audio);
        const float peakIn=audio.input.load(),peakOut=audio.output.load();
        bool redraw=peakIn!=meters.in||peakOut!=meters.out;
        meters.in=peakIn;meters.out=peakOut;
        if(meterTick++%10==0){
            auto line=audio.io?String("DSP 48 kHz   CPU ")+String(cpu(),1)+"%    "+String(int(memoryMB()))+" MB":uiText("Audio tidak aktif","Audio inactive");
            redraw|=meters.info!=line;meters.info=line;
        }
        if(redraw)meters.repaint();
    }
    int split()const{return getWidth()<1000?214:getWidth()<1300?248:280;}
    void paint(Graphics& g)override{
        using namespace colour;g.fillAll(base);
        g.setColour(rail);g.fillRect(0,0,split(),getHeight());
        g.setColour(line.withAlpha(.23f));g.drawVerticalLine(split()-1,0,float(meters.getY()));
        g.setColour(ink);g.drawImageWithin(mark,12,5,88,44,RectanglePlacement::centred,true);
        title(g,{106,9,split()-110,34},"Equalizer",19,true);
        title(g,{split()+16,9,undo.getX()-split()-18,34},uiText("EQ parametrik","Parametric EQ"),20,true);
        if(undo.getX()-split()>322){
            const bool active=audio.io&&audio.io->isPlaying();
            auto state=Rectangle<int>(split()+174,14,124,25);
            g.setColour(ink.withAlpha(.085f));g.fillRoundedRectangle(state.toFloat(),12.5f);
            g.setColour(active?ink:muted);g.fillEllipse(float(state.getX()+11),23.f,7.f,7.f);
            title(g,state.withTrimmedLeft(25),active?(session.directMic?(audio.directReady?uiText("Direct Mic aktif","Direct Mic active"):uiText("APO menunggu","APO waiting")):session.cable.isEmpty()?uiText("Tes lokal","Local test"):uiText("Kabel aktif","Cable active")):uiText("Mic mati","Mic off"),14,true,active?ink:muted);
        }
        title(g,{split()+16,add.getY()-1,164,32},uiText("Rantai filter","Filter chain"),18,true);
        if(obs.getX()-split()>280)title(g,{split()+146,add.getY()-1,110,32},String(cfg.count)+uiText(" filter"," filters"),14,false,muted);
    }
    void resized() override {
        int w=getWidth(),h=getHeight(),x=split()+16,r=w-16,width=r-x;
        int top=54,bottom=h-60;
        meters.setBounds(0,bottom,w,60);
        start.setBounds(w/2-82,bottom+10,164,40);
        const int available=bottom-top;
        const int sideHeight=available>=526?available:Left::visibleHeight(available);
        sidebar.setBounds(0,top,split(),sideHeight);
        left.setSize(split()-(sidebar.getHeight()<526?10:0),526);
        auto head=Rectangle<int>(x,11,width,30);
        mode.setBounds(head.removeFromRight(38));
        for(auto* b:{&help,&more,&bypass,&undo})b->setBounds(head.removeFromRight(w<930?86:96).reduced(2,0));
        const int desired=std::clamp(int(available*.4),112,330);
        const int rows=std::max(1,(available-desired-108)/38);
        const int graphH=available-108-rows*38;
        plot.setBounds(x,top,width,graphH);
        auto knobs=Rectangle<int>(x,plot.getBottom()+6,width,28);
        band.setBounds(knobs.removeFromLeft(94));knobs.removeFromLeft(8);
        int third=knobs.getWidth()/3;
        hz.setBounds(knobs.removeFromLeft(third));db.setBounds(knobs.removeFromLeft(third));q.setBounds(knobs);
        int y=knobs.getBottom()+10;
        vst.setBounds(r-88,y,88,29);add.setBounds(r-182,y,88,29);obs.setBounds(r-282,y,94,29);
        filters.setBounds(x,y+34,width,rows*38);list.setSize(width-12,std::max(38,cfg.count*38));
        status.setBounds(x,bottom-29,width,26);
        if(settingsOverlay)settingsOverlay->setBounds(getLocalBounds());
    }
};
}
