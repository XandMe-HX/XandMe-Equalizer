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
    Rectangle<int> bandCard, chainCard;
    TextButton bass{"Bass +3 dB"},voiceButton{uiText("Voice Changer","Voice Changer")};
    double animation=-1,lastCheck=0;
    bool statusError=false;
    TooltipWindow tips{this,550};
    std::deque<Session> history,redoStack;
    String monitorEndpoint;
    void setRawMonitor(bool raw){
        session.rawMonitor=raw;audio.listen.rawMonitor=raw;
        left.source.setButtonText(raw?uiText("Asli","Raw"):uiText("Hasil","Filtered"));
        left.source.setToggleState(raw,dontSendNotification);
    }
    ScanJob scan;
    std::unique_ptr<FileChooser> chooser;
    bool pending=false,wantsAudio=false,scanning=false,preview=false;
    std::atomic<bool> listChanged{false};
    bool keyOK=false;
    int ticks=0,restoreSlot=-1;
    unsigned meterTick=0;
    unsigned checkpoint=0;
    std::function<void()> hide,exit;
    Component::SafePointer<Panel> self(){return this;}
    explicit Panel(bool test=false):preview(test) {
        bool restored=!test&&session.load(Session::settings(),true);
        for(Component* c:std::array<Component*,17>{&sidebar,&filters,&meters,&band,&hz,&db,&q,&plot,&undo,&bypass,&more,&help,&add,&vst,&status,&left,&list}) {
            if(c!=&left&&c!=&list)addAndMakeVisible(*c);
        }
        addAndMakeVisible(bass);addAndMakeVisible(voiceButton);
        voiceButton.setTooltip(uiText("Buka studio pengubah nada mikrofon","Open microphone pitch studio"));
        voiceButton.onClick=[this]{openVoiceStudio();};
        bass.onClick=[this]{
            if(!cfg.active(Eq))return;
            remember();
            for(auto& b:cfg.bands)if(b.hz<=150.f)b.gain=std::min(15.f,b.gain+3.f);
            selectBand();adjust();refresh();
        };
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
            if(id==Gate||id==VoicePitch||id==Denoise){filterSettings(id);return;}
            if(id<Builtins)return;
            auto& s=audio.rack.slots[id-Builtins];
            if(s.fx)s.show();else choosePlugin(false,id);
        };
        status.setFont(font(15));status.setJustificationType(Justification::centredLeft);
        left.presets.onChange=[this]{
            int p=left.presets.getSelectedItemIndex();if(p<0)return;
            remember();Config next=preset(p);
            for(int n=0;n<cfg.count;++n){
                int id=cfg.order[n];if(id<Builtins)continue;
                next.order[next.count++]=id;next.enabled[id]=cfg.enabled[id];
            }
            for(int i=0;i<Builtins;++i)session.labels[i].clear();cfg=next;refresh();publish();
        };
        left.save.onClick=[this]{filePreset(true);};left.load.onClick=[this]{filePreset(false);};
        setRawMonitor(session.rawMonitor);
        left.source.onClick=[this]{setRawMonitor(!session.rawMonitor);};
        left.phones.onChange=[this]{
            session.headphones=left.phones.getSelectedId()==1?String{}:left.phones.getText();
            audio.listen.enabled=false;left.monitor.setToggleState(false,dontSendNotification);
            Stream::closeDevice(audio.monitor);audio.listen.error=false;
            if(audio.clip.state>=Clip::PlayA)audio.clip.state=Clip::Ready;
            monitorEndpoint=resolveMonitor();activity();
            say(uiText("Output monitor dipilih. Aktifkan Dengar untuk memulai.","Monitor device selected. Turn on Listen to begin."));
        };
        left.mic.onChange=left.output.onChange=[this]{
            session.mic=left.mic.getText();session.cable=left.output.getSelectedId()>1?left.output.getText():String{};
            left.monitor.setToggleState(false,dontSendNotification);
            audio.listen.enabled=false;reopen();
        };
        left.route.onClick=[] {URL("https://vb-audio.com/Cable/").launchInDefaultBrowser();};
        start.onClick=[this]{session.guided=true;wantsAudio=!wantsAudio;reopen();};
        left.volume.onValueChange=[this]{audio.listen.volume=float(left.volume.getValue())*.01f;};
        left.monitor.onClick=[this]{
            if(left.monitor.getToggleState()){
                if(!ensureAudio()||!monitorReady()){left.monitor.setToggleState(false,dontSendNotification);return;}
                audio.listen.enabled=true;say(uiText("Monitor aktif. Pakai earphone. Turunkan Volume bila suara berulang.","Monitor on. Use headphones. Reduce volume if you hear feedback."));
            }else {audio.listen.enabled=false;say(uiText("Monitor mati","Monitor off"));}
        };
        left.rec.onClick=[this]{if(ensureAudio())audio.clip.record();};
        left.a.onClick=[this]{play(Clip::PlayA);};left.b.onClick=[this]{play(Clip::PlayB);};
        undo.onClick=[this]{undoLast();};
        bypass.onClick=[this]{toggle();};bypass.setTooltip(uiText("Lewati seluruh rantai | Ctrl+Alt+B","Bypass all filters | Ctrl+Alt+B"));
        more.onClick=[this]{settings();};help.onClick=[this]{guide();};
        add.onClick=[this]{addFilter();};vst.onClick=[this]{pluginMenu();};
        motionChanged();setTheme(session.light);
        if(!test&&audio.type){audio.type->addListener(this);listChanged=true;}
        else {left.output.addItem(uiText("Tes lokal","Local test"),1);left.output.setSelectedId(1,dontSendNotification);}
        if(!restored)cfg=preset(11);
        if(!hasVst()){
            auto current=session.encode(false);
            for(int i=0;i<12;++i){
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
        start.setColour(TextButton::buttonColourId,colour::accent);
        start.setColour(TextButton::textColourOffId,Colours::white);
        if(auto* window=findParentComponentOfClass<DocumentWindow>()){window->setBackgroundColour(colour::rail);window->setColour(DocumentWindow::textColourId,colour::ink);window->repaint();}
        status.setColour(Label::textColourId,statusError?colour::amber:colour::muted);
        mode.setTitle(light?uiText("Mode gelap","Dark mode"):uiText("Mode terang","Light mode"));mode.setTooltip(mode.getTitle());
        sendLookAndFeelChange();repaint();
    }
    void motionChanged(){
        bool move=session.motion!=2&&motionEnabled();
        filters.animate=sidebar.animate=meters.animate=move;
        for(auto& r:list.rows)r.spotlight=move&&session.motion==0;
        if(!move){animation=-1;plot.reveal=1;plot.repaint();}
    }
    void entrance(){
        if(!preview&&session.motion!=2&&motionEnabled()){animation=Time::getMillisecondCounterHiRes();plot.reveal=0;startTimer(16);}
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
            + uiText("2. Untuk Discord atau OBS, pilih CABLE Input di sini dan CABLE Output sebagai mic tujuan. Biarkan speaker atau headphone sebagai keluaran Windows. Matikan Audio Desktop di OBS untuk rekaman mic saja.\n\n","2. For Discord or OBS choose CABLE Input here and CABLE Output as the destination mic. Keep Windows on speakers or headphones. Disable Desktop Audio in OBS for mic-only recordings.\n\n")
            + uiText("3. Gunakan headphone dengan volume rendah untuk tes A/B. Rekaman hanya di RAM. Tombol X keluar sepenuhnya. Minimalkan ke taskbar atau pilih Pengaturan > Simpan ke tray.\n\n","3. Test A/B at low volume on headphones. Clips stay in RAM. X exits completely. Minimize to the taskbar or use Settings > Hide to tray.\n\n")
            + uiText("4. OBS Studio menyediakan skrip asli dan impor setelan. Untuk ReaPlugs gunakan Mic/Aux > Filter > Buka antarmuka plugin di OBS. Editor VST3 ada di baris plugin XandMe.\n\n","4. Use the OBS script or import settings. For ReaPlugs select Mic/Aux > Filters > Open Plugin Interface in OBS. VST3 editors open from the filter row.\n\n")
            + uiText("Geser titik EQ untuk mengubah Hz dan dB. Q mengatur lebar band. Ctrl+Alt+B untuk bypass. Ctrl+Z untuk urungkan.","Drag EQ points to set frequency and gain. Q controls bandwidth. Ctrl+Alt+B bypasses filters. Ctrl+Z undoes a change."),
            uiText("Mengerti","Got it"),this);
    }
    void audioDeviceListChanged()override{listChanged=true;}
    String resolveMonitor(){
        if(!audio.type)return {};
        auto names=audio.type->getDeviceNames(false);
        int idx=session.headphones.isEmpty()?audio.type->getDefaultDeviceIndex(false):names.indexOf(session.headphones);
        return idx>=0&&idx<names.size()&&!cableName(names[idx])?names[idx]:String{};
    }
    void devices(){
        if(!audio.type)return;
        audio.type->scanForDevices();
        auto inputs=audio.type->getDeviceNames(true),outputs=audio.type->getDeviceNames(false);
        auto& l=left;l.mic.clear(dontSendNotification);l.output.clear(dontSendNotification);l.phones.clear(dontSendNotification);
        l.output.addItem(uiText("Tes lokal","Local test"),1);
        l.phones.addItem(uiText("Bawaan Windows","Windows default"),1);
        if(!microphoneName(session.mic))session.mic.clear();
        if(reservedCable(session.cable)||!cableName(session.cable))session.cable.clear();
        for(auto name:inputs)if(microphoneName(name))l.mic.addItem(name,l.mic.getNumItems()+1);
        for(auto name:outputs){
            if(reservedCable(name))continue;
            auto& box=cableName(name)?l.output:l.phones;
            box.addItem(name,box.getNumItems()+1);
        }
        if(session.mic.isEmpty()&&l.mic.getNumItems()>0)session.mic=l.mic.getItemText(0);
        // A new session starts locally. Only an explicit cable selection can send audio.
        auto set=[](ComboBox& box,String name){
            if(name.isEmpty())return;
            for(int i=0;i<box.getNumItems();++i)if(box.getItemText(i)==name){box.setSelectedItemIndex(i,dontSendNotification);return;}
            box.addItem(name,box.getNumItems()+1);box.setSelectedItemIndex(box.getNumItems()-1,dontSendNotification);
        };
        if(session.headphones.isEmpty())l.phones.setSelectedId(1,dontSendNotification);
        monitorEndpoint=resolveMonitor();
        if(audio.monitor&&audio.headphones!=monitorEndpoint)audio.listen.error=true;
        l.phones.setTooltip(monitorEndpoint.isEmpty()?uiText("Pilih output fisik","Choose a physical output"):monitorEndpoint);
        set(l.mic,session.mic);set(l.phones,session.headphones);
        if(session.cable.isEmpty())l.output.setSelectedId(1,dontSendNotification);else set(l.output,session.cable);
        listChanged=false;activity();
    }
    void reopen(){
        audio.stop();pending=false;meterTick=0;audio.mic=session.mic;audio.cable=session.cable;audio.headphones=monitorEndpoint;
        String error;
        if(wantsAudio){
            if(!audio.type||!audio.type->getDeviceNames(true).contains(audio.mic)||
              (audio.cable.isNotEmpty()&&!audio.type->getDeviceNames(false).contains(audio.cable)))
                error=uiText("Menunggu perangkat yang dipilih. Periksa sambungan atau pilih perangkat lain.","Waiting for the device. Check its connection or select another device.");
            else error=audio.start(cfg);
            if(error.isEmpty()&&audio.listen.enabled){error=audio.openMonitor();if(error.isNotEmpty()){audio.listen.enabled=false;left.monitor.setToggleState(false,dontSendNotification);}}
        }else{audio.listen.enabled=false;left.monitor.setToggleState(false,dontSendNotification);}
        if(!audio.io){
            meters.in=meters.out=0;meters.info=uiText("Audio tidak aktif","Audio inactive");
            plot.levels.fill(0);plot.ring.fill(0);plot.repaint();meters.repaint();
        }
        if(error.isNotEmpty())say(error,true);
        else say(!wantsAudio?uiText("Audio berhenti","Audio stopped"):session.cable.isEmpty()?uiText("Tes lokal aktif | Suara belum dikirim ke aplikasi lain","Local test active | Audio stays in this app"):uiText("Aktif | Pilih CABLE Output di Discord atau OBS","Active | Select CABLE Output in Discord or OBS"));
        start.setButtonText(wantsAudio?uiText("Hentikan audio","Stop audio"):uiText("Mulai audio","Start audio"));
        activity();resized();repaint(0,0,getWidth(),54);
    }
    bool ensureAudio(){
        if(!audio.io){session.guided=true;wantsAudio=true;reopen();}
        return audio.io&&audio.io->isPlaying();
    }
    bool monitorReady(){
        audio.headphones=monitorEndpoint;auto error=audio.openMonitor();
        if(error.isNotEmpty()){say(error,true);return false;}return true;
    }
    void play(int mode){
        if(!monitorReady())return;
        int ready=Clip::Ready;audio.clip.state.compare_exchange_strong(ready,mode);
    }
    void activity(){
        auto state=audio.clip.state.load();
        bool active=audio.io&&audio.io->isPlaying();
        bool ready=!preview&&(active||session.mic.isNotEmpty());
        left.monitor.setEnabled(ready&&monitorEndpoint.isNotEmpty());
        left.volume.setEnabled(!preview);
        if(preview)return;
        left.monitor.setTooltip(uiText("Pakai earphone. Menyalakan monitor juga memulai mikrofon.","Use headphones. Monitoring also starts the microphone."));
        left.rec.setEnabled(ready&&state<Clip::PlayA);
        left.rec.setButtonText(state==Clip::Recording?uiText("Hentikan tes ","Stop test ")+String(audio.clip.length.load()/100)+uiText(" dtk"," s"):uiText("Rekam tes 10 dtk","Record 10 s"));
        for(auto* b:{&left.a,&left.b}){b->setEnabled(state==Clip::Ready&&monitorEndpoint.isNotEmpty());b->setTooltip(uiText("Rekam tes dan pilih headphone","Record a test and choose headphones"));}
        left.a.setToggleState(state==Clip::PlayA,dontSendNotification);
        left.b.setToggleState(state==Clip::PlayB,dontSendNotification);
    }
    void selectBand(){
        auto v=cfg.bands[plot.band];band.setSelectedItemIndex(plot.band,dontSendNotification);
        hz.setValue(v.hz,dontSendNotification);db.setValue(v.gain,dontSendNotification);q.setValue(v.q,dontSendNotification);
        plot.repaint();
    }
    void publish(){pending=audio.io&&!audio.commands.push(cfg);}
    void adjust(){repaint(0,0,getWidth(),54);left.presets.setSelectedId(0,dontSendNotification);plot.rebuild();publish();}
    void refresh(){
        repaint(0,0,getWidth(),54);
        bass.setEnabled(cfg.active(Eq));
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
        if(preview||!k.getModifiers().isCtrlDown())return false;
        if(k.getKeyCode()==session.monitorKey){left.monitor.triggerClick();return true;}
        if(k.getKeyCode()==session.findKey){findFilter();return true;}
        switch(k.getKeyCode()){
            case 'Z':undoLast(k.getModifiers().isShiftDown());return true;
            case 'Y':undoLast(true);return true;
            default:return false;
        }
    }
    Component::SafePointer<VoiceStudio> voicePage;
    void openVoiceStudio(){
        if(voicePage)return;
        const bool present=cfg.index(VoicePitch)>=0;
        auto choice=std::make_shared<VoiceStudio>(present?cfg.value[VoicePitch]:0.f,present&&cfg.enabled[VoicePitch]);
        voicePage=choice.get();
        addAndMakeVisible(*choice);
        choice->setBounds(getLocalBounds());
        const bool listening=audio.listen.enabled.load();
        auto endPreview=[p=self(),listening]{
            if(!p)return;
            p->audio.auditionPitch=Stream::noAudition;
            if(!listening)p->audio.listen.enabled=false;
        };
        choice->stop.onClick=[endPreview,v=choice.get()]{
            endPreview();
            v->endTest();
            v->hint.setText(uiText("Tes selesai.","Test ended."),dontSendNotification);
        };
        choice->hint.setText(uiText("Gunakan headphone. A dan B hanya menguji nada pada mic aktif.","Use headphones. A and B audition pitch only on an active mic."),dontSendNotification);
        choice->audition=[p=self(),v=choice.get(),endPreview](float amount){
            if(!p)return;
            if(!p->audio.io || !p->audio.io->isPlaying() || p->audio.clip.state>=Clip::PlayA){
                endPreview();
                v->endTest();
                v->hint.setText(uiText("Kembali, pilih mic dan mulai audio. Tunggu rekaman selesai diputar.","Go back, select a mic and start audio. Wait for playback to finish."),dontSendNotification);
                return;
            }
            if(!p->monitorReady()){
                endPreview();
                v->endTest();
                v->hint.setText(p->status.getText(),dontSendNotification);
                return;
            }
            p->audio.auditionPitch=amount;
            p->audio.listen.enabled=true;
            v->hint.setText(uiText("Tes headphone � ","Headphone test � ")+String(amount,1)+" st",dontSendNotification);
        };
        choice->enterModalState(true,ModalCallbackFunction::create([p=self(),choice,endPreview](int ok){
            endPreview();
            if(!p)return;
            p->removeChildComponent(choice.get());
            p->voicePage=nullptr;
            p->voiceButton.grabKeyboardFocus();
            if(!ok)return;
            Config next=p->cfg;
            if(next.index(VoicePitch)<0){
                if(!choice->active.getToggleState())return;
                if(next.count>=Max){p->say(uiText("Rantai filter penuh","Filter chain full"),true);return;}
                const int limit=next.index(Limit),at=limit>=0?limit:next.count;
                for(int i=next.count;i>at;--i)next.order[i]=next.order[i-1];
                next.order[at]=VoicePitch;++next.count;
            }
            next.value[VoicePitch]=float(choice->pitch.getValue());
            next.enabled[VoicePitch]=choice->active.getToggleState();
            p->remember();p->cfg=next;p->refresh();p->adjust();
            p->say(next.enabled[VoicePitch]?uiText("Voice Changer diterapkan. Aktifkan Dengar melalui headphone untuk tes.","Voice Changer applied. Use headphone monitoring to test."):uiText("Voice Changer nonaktif","Voice Changer disabled"));
        }),false);
    }
    void filterSettings(int id){
        if(id==VoicePitch){openVoiceStudio();return;}
        if(id!=Gate&&id!=Denoise)return;
        if(cfg.index(id)<0)return;
        const bool gate=id==Gate;
        auto* box=new AlertWindow(gate?uiText("Noise Gate | Pengaturan","Noise Gate | Settings"):uiText("RNNoise | Pengaturan","RNNoise | Settings"),
            gate?uiText("Ambang buka: suara lebih keras membuka gate. Ambang tutup tidak boleh lebih tinggi dari ambang buka. Attack mengatur kecepatan buka, Hold menahan gate, Release memperhalus penutupan. Untuk menaikkan suara setelah gate, gunakan Gain. Ukur noise sebelum menaikkan ambang.","Open threshold: louder audio opens the gate. Close threshold must not exceed open threshold. Attack controls opening speed; hold keeps it open; release smooths closing. Use Gain after the gate to increase output. Measure ambient noise first."):
                 uiText("Kekuatan tinggi dapat menekan suara pelan. Pemulihan vokal maksimal +6 dB hanya bekerja saat model mendeteksi kemungkinan ucapan tinggi. Ini bukan isolasi arah atau pembatalan gema speaker.","High strength may attenuate quiet speech. Speech recovery up to +6 dB only boosts likely speech. This is not directional isolation or speaker echo cancellation."),MessageBoxIconType::NoIcon);
        box->addTextEditor("amount",String(cfg.value[id],1),gate?uiText("Ambang buka (dB)","Open threshold (dB)"):uiText("Kekuatan RNNoise (0–100%)","RNNoise strength (0–100%)"));
        if(gate){
            box->addTextEditor("close",String(std::max(-95.f,cfg.value[Gate]-cfg.gateHysteresis),1),uiText("Ambang tutup (dB)","Close threshold (dB)"));
            box->addTextEditor("attack",String(cfg.gateAttack,1),uiText("Attack (1–1000 ms)","Attack (1–1000 ms)"));
            box->addTextEditor("hold",String(cfg.gateHold,0),uiText("Hold (0–500 ms)","Hold (0–500 ms)"));
            box->addTextEditor("release",String(cfg.gateRelease,0),uiText("Release (10–800 ms)","Release (10–800 ms)"));
        }
        if(id==Denoise)box->addTextEditor("makeup",String(cfg.noiseMakeup,1),uiText("Pemulihan vokal (0–6 dB)","Speech recovery (0–6 dB)"));
        StringArray states;states.add(uiText("Nonaktif","Disabled"));states.add(uiText("Aktif","Enabled"));
        box->addComboBox("active",states,uiText("Status filter","Filter status"));
        box->getComboBoxComponent("active")->setSelectedItemIndex(cfg.enabled[id]?1:0,dontSendNotification);
        box->addButton(uiText("Terapkan","Apply"),1,KeyPress(KeyPress::returnKey));
        box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box,id,gate](int ok){
            if(!p||!ok||p->cfg.index(id)<0)return;
            auto read=[box](const String& key,float lo,float hi,float& dest){
                auto s=box->getTextEditorContents(key).trim();
                if(s.isEmpty()||s.length()>16||!s.containsOnly("0123456789.-+"))return false;
                const char* start=s.toRawUTF8();char* end=nullptr;float value=std::strtof(start,&end);
                if(end==start||*end||!within(value,lo,hi))return false;dest=value;return true;
            };
            Config next=p->cfg;auto range=ranges[id];float close=0;
            if(!read("amount",range.lo,range.hi,next.value[id])||
                (id==Denoise&&!read("makeup",0,6,next.noiseMakeup))||
                (gate&&(!read("close",-95,next.value[Gate],close)||next.value[Gate]-close>70||!read("attack",1,1000,next.gateAttack)||!read("hold",0,500,next.gateHold)||!read("release",10,800,next.gateRelease)))){
                p->say(uiText("Nilai filter tidak valid. Buka pengaturan dan periksa batas angka.","Invalid filter value. Reopen settings and check the numeric limits."),true);return;
            }
            if(gate)next.gateHysteresis=next.value[Gate]-close;
            next.enabled[id]=box->getComboBoxComponent("active")->getSelectedItemIndex()==1;
            p->remember();p->cfg=next;p->refresh();p->adjust();
        }),true);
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
        auto* box=new AlertWindow(uiText("Cari filter","Find filter"),uiText("Ketik nama filter untuk membuka barisnya.","Enter part of the filter name."),MessageBoxIconType::NoIcon);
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
        box->getTextEditor("query")->grabKeyboardFocus();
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
        for(int i=0;i<Builtins;++i)menu.addItem(i+1,filterLabel(i),cfg.index(i)<0,cfg.index(i)>=0);
        menu.addSeparator();menu.addItem(30,uiText("Plugin VST3...","VST3 plugin..."));
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&add),[p=self()](int id){
            if(!p||!id)return;
            if(id==30){p->pluginMenu();return;}
            if(p->cfg.index(id-1)>=0||p->cfg.count>=Max)return;
            p->remember();p->cfg.order[p->cfg.count++]=id-1;p->cfg.enabled[id-1]=true;
            p->refresh();p->adjust();p->filters.setViewPositionProportionately(0,1);
        });
    }
    void storePlugins(){
        for(int i=0;i<plugins;++i)if(auto* fx=audio.rack.slots[i].fx.get()){
            MemoryBlock state;fx->getStateInformation(state);
            if(state.getSize()<=1024*1024)session.saved[i].state=std::move(state);
            else say(uiText("State VST3 melebihi 1 MiB. Setelan plugin ini tidak disimpan.","Plugin state exceeds 1 MiB and was not saved."),true);
        }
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
            m.addItem(6,uiText("Ubah nama","Rename"));
            m.addItem(1,cfg.enabled[id]?uiText("Nonaktifkan","Disable"):uiText("Aktifkan","Enable"),row->on.isEnabled());
            m.addItem(2,id<Builtins?uiText("Atur ulang nilai","Reset value"):uiText("Buka editor","Open editor"),true,false,glyph(4));
            m.addSeparator();m.addItem(3,uiText("Naikkan","Move up"),row->up.isEnabled(),false,glyph(0));m.addItem(4,uiText("Turunkan","Move down"),row->down.isEnabled(),false,glyph(1));
            m.addSeparator();m.addItem(5,uiText("Hapus filter","Remove filter"),true,false,glyph(2));
            m.showMenuAsync(PopupMenu::Options(),[p=self(),id](int action){
                if(!p||!action||p->cfg.index(id)<0)return;
                auto& r=p->list.rows[id];
                if(action==1)r.on.triggerClick();
                if(action==2){
                    if(id>=Builtins)r.editor.triggerClick();
                    else{p->remember();p->cfg.value[id]=ranges[id].initial;p->refresh();p->adjust();}
                }
                if(action==3||action==4)p->list.shift(id,action==3?-1:1);
                if(action==5)p->removeFilter(id);
                if(action==6)p->renameFilter(id);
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
            if(!script.existsAsFile()){p->say(uiText("Skrip pendamping tidak ditemukan. Gunakan pemasang versi 0.4.0.","Companion script missing. Reinstall this version."),true);return;}
            script.revealToUser();
            AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Rantai asli OBS","Native OBS chain"),
                String(uiText("Di OBS, buka Alat > Skrip > + dan pilih XandMe-OBS.lua dari folder yang terbuka.\n\n","In OBS choose Tools > Scripts > + and select XandMe-OBS.lua from the folder shown.\n\n"))
                + uiText("Pilih sumber mikrofon fisik tanpa filter. Tekan Pasang 6 filter + slot VST 2.x. Buka Filter OBS, pilih ReaComp di XM 05b dan tekan Open Plugin Interface.\n\n","Choose an unfiltered mic. Add the six filters and VST2 slot. Open OBS Filters, choose ReaComp in XM 05b and click Open Plugin Interface.\n\n")
                + uiText("Gunakan satu jalur audio. Hentikan audio XandMe saat memakai rantai asli di OBS. Editor VST2 berjalan di OBS.","Use one audio path. Stop XandMe audio while using the native OBS chain. The VST2 editor runs in OBS."),
                uiText("Mengerti","Got it"),p.getComponent());
        });
    }
    void openObs(){
        const auto scenes=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("obs-studio/basic/scenes");
        chooser=std::make_unique<FileChooser>(uiText("Pilih koleksi adegan OBS","Select OBS scene collection"),scenes,"*.json");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[p=self()](const FileChooser& fc){
            File file=fc.getResult();if(!p||file==File{})return;
            ObsPreset result;
            if(!file.hasFileExtension("json")||!file.existsAsFile()||file.getSize()>8*1024*1024||!result.parse(file.loadFileAsString())){
                p->say(uiText("Koleksi OBS tidak valid atau mic aktif tidak punya filter. Maksimal 8 MiB.","Invalid OBS collection or no active mic filters. Limit 8 MiB."),true);return;
            }
            if(result.effects.isEmpty()){
                AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Filter OBS","OBS filters"),result.details(false),uiText("Tutup","Close"),p.getComponent());return;
            }
            AlertWindow::showOkCancelBox(MessageBoxIconType::InfoIcon,uiText("Filter mic dari OBS","OBS microphone filters"),result.details(),
                uiText("Terapkan","Apply"),uiText("Batal","Cancel"),p.getComponent(),ModalCallbackFunction::create([p,next=result.cfg](int answer){
                    if(!p||answer!=1)return;
                    p->audio.stop();p->storePlugins();p->remember();
                    for(auto& slot:p->audio.rack.slots)slot.reset();
                    p->session.saved={};p->session.labels={};p->cfg=next;p->refresh();p->adjust();p->reopen();
                    if(!p->wantsAudio||p->audio.io)p->say(uiText("Filter OBS diterapkan. Periksa suara dengan tes A/B.","OBS settings applied. Check the A/B comparison."));
                }));
        });
    }
    void filePreset(bool save) {
        chooser=std::make_unique<FileChooser>(save?uiText("Ekspor preset","Export preset"):uiText("Impor preset","Import preset"),
            File::getSpecialLocation(File::userDocumentsDirectory).getChildFile(save?"Suara.xmeq":""),"*.xmeq");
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
                if(p->session.save(f,false))p->say(uiText("Preset tersimpan | ","Preset saved | ")+f.getFileName());
                else p->say(uiText("Gagal menyimpan. Pilih folder dokumen pribadi.","Could not save. Choose your Documents folder."),true);
            }else{
                Session next=p->session;
                if(!next.load(f,false)){p->say(uiText("Format preset tidak valid. Pilih file .xmeq lain.","Invalid preset. Select another .xmeq file."),true);return;}
                p->audio.stop();p->storePlugins();p->remember();
                for(auto& slot:p->audio.rack.slots)slot.reset();
                p->session=std::move(next);p->refresh();p->adjust();p->reopen();
                p->say(p->hasVst()?uiText("Preset dibuka. Pilih ulang VST3 tepercaya untuk memulihkan setelannya.","Preset opened. Reselect trusted VST3 files to restore settings."):uiText("Preset dibuka | ","Preset opened | ")+f.getFileName());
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
            if(!p||!id)return;
            if(id==3){p->scan.cancel();p->scanning=false;p->say(uiText("Pemindaian dibatalkan","Scan cancelled"));}
            else if(id<=2)p->choosePlugin(id==2,-1);
            else if(id-10<int(p->scan.found.size()))p->activate(p->scan.found[id-10]);
        });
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
        if(target<0) for(int id=Builtins;id<Max;++id)
            if(!audio.rack.slots[id-Builtins].fx&&session.saved[id-Builtins].uid==d.createIdentifierString()){target=id;break;}
        if(target<0)for(int id=Builtins;id<Max;++id)if(cfg.index(id)<0){target=id;break;}
        if(target<0){say(uiText("Maksimal enam efek VST3. Hapus salah satu dulu.","Six VST3 effects maximum. Remove one first."),true);return;}
        int i=target-Builtins;auto& s=session.saved[i];auto& slot=audio.rack.slots[i];
        if(s.uid.isNotEmpty()&&s.uid!=d.createIdentifierString()){say(uiText("ID plugin tidak cocok dengan preset.","Plugin ID does not match the preset."),true);return;}
        audio.stop();
        auto error=slot.load(audio.rack.formats,d);
        if(error.isNotEmpty()){reopen();say(error,true);return;}
        remember();
        if(s.uid.isNotEmpty()&&s.state.getSize()>0)slot.fx->setStateInformation(s.state.getData(),int(s.state.getSize()));
        s.uid=d.createIdentifierString();s.name=d.name;
        if(cfg.index(target)<0){cfg.order[cfg.count++]=target;cfg.enabled[target]=true;}
        refresh();adjust();reopen();filters.setViewPositionProportionately(0,1);say(d.name+uiText(" dimuat"," loaded"));
    }
    void pairLumi(){
        if(audio.bridge.active()){audio.bridge.stop();say(uiText("Jalur Lumi berhenti","Lumi bridge stopped"));return;}
        if(!audio.io||!audio.io->isPlaying()){say(uiText("Mulai audio sebelum pairing","Start audio before pairing"),true);return;}
        auto* box=new AlertWindow(uiText("Pair Lumi","Pair Lumi"),
            uiText("Tempel kode dari Companion. Hanya mic hasil DSP dikirim ke loopback selama Lumi aktif.","Paste Companion code. Only processed mic is sent over loopback while Lumi listens."),MessageBoxIconType::NoIcon);
        box->addTextEditor("code",{});box->getTextEditor("code")->setInputRestrictions(38,"0123456789abcdef:");
        box->addButton(uiText("Pair","Pair"),1,KeyPress(KeyPress::returnKey));
        box->addButton(uiText("Batal","Cancel"),0,KeyPress(KeyPress::escapeKey));
        box->enterModalState(true,ModalCallbackFunction::create([p=self(),box](int ok){
            if(!p||!ok||!p->audio.io||!p->audio.io->isPlaying())return;
            if(!p->audio.bridge.start(box->getTextEditorContents("code").trim()))p->say(uiText("Kode pairing tidak valid","Invalid pairing code"),true);
            else p->say(uiText("Pairing Lumi diaktifkan; menunggu penerima lokal.","Lumi pairing enabled; waiting for local receiver."));
        }),true);
    }
    void settings(){
        PopupMenu m,rat,attack,rel,language;
        language.addItem(14,"Bahasa Indonesia",true,!session.english);language.addItem(15,"English",true,session.english);
        m.addSubMenu("Bahasa / Language",language);
        m.addItem(8,uiText("Ikuti tema Windows","Follow Windows theme"),true,session.followSystem);
        PopupMenu speed;
        speed.addItem(9,uiText("Penuh","Full"),true,session.motion==0);speed.addItem(10,uiText("Seimbang","Balanced"),true,session.motion==1);speed.addItem(11,uiText("Hemat","Performance"),true,session.motion==2);
        m.addSubMenu(uiText("Animasi dan meter","Motion and meters"),speed);
        m.addItem(12,uiText("Ulangi   Ctrl+Y","Redo   Ctrl+Y"),!redoStack.empty());
        m.addItem(13,String(uiText("Cari filter   Ctrl+","Find filter   Ctrl+"))+String::charToString(juce_wchar(session.findKey)));
        PopupMenu shortcuts,monitorKeys,findKeys;
        for(int i:{'M','L','J'})monitorKeys.addItem(8000+i,"Ctrl+"+String::charToString(juce_wchar(i)),true,i==session.monitorKey);
        for(int i:{'K','F','G'})findKeys.addItem(8100+i,"Ctrl+"+String::charToString(juce_wchar(i)),true,i==session.findKey);
        shortcuts.addSubMenu(uiText("Dengar","Listen"),monitorKeys);shortcuts.addSubMenu(uiText("Cari filter","Find filter"),findKeys);
        m.addSubMenu(uiText("Pintasan","Shortcuts"),shortcuts);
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
        m.addItem(16,audio.bridge.active()?uiText("Hentikan pairing Lumi","Stop Lumi pairing"):uiText("Pair Lumi (lokal)","Pair Lumi (local)"));
        m.addItem(2,uiText("Segarkan perangkat","Refresh devices"));m.addItem(3,uiText("Statistik audio","Audio diagnostics"));m.addItem(4,uiText("Simpan ke tray","Hide to tray"));m.addItem(5,uiText("Keluar","Exit"));
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(&more),[p=self()](int v){
            if(!p||!v)return;
            if(v==1){if(!setAutostart(!autostart()))p->say(uiText("Windows menolak pengaturan startup","Windows rejected the startup change"),true);}
            else if(v==2){p->devices();p->reopen();}
            else if(v>=8100)p->session.findKey=v-8100;
            else if(v>=8000)p->session.monitorKey=v-8000;
            else if(v==8){p->session.followSystem=!p->session.followSystem;if(p->session.followSystem)p->setTheme(!Desktop::getInstance().isDarkModeActive());}
            else if(v>=9&&v<=11){p->session.motion=v-9;p->motionChanged();p->entrance();}
            else if(v==12)p->undoLast(true);
            else if(v==13)p->findFilter();
            else if(v==16)p->pairLumi();
            else if(v==14||v==15){
                p->session.english=v==15;
                p->say(p->session.english?"Close and reopen XandMe to apply English.":"Tutup dan buka XandMe untuk memakai bahasa Indonesia.");
            }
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
        text+=uiText("\n\nAngka driver belum mencakup DSP, plugin, atau VB-CABLE.\nCtrl+Alt+B   ","\n\nDriver values exclude DSP, plugins and VB-CABLE.\nCtrl+Alt+B   ")+String(keyOK?uiText("Terdaftar","Registered"):uiText("Tidak tersedia","Unavailable"));
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,uiText("Statistik audio","Audio diagnostics"),text,uiText("Tutup","Close"),this);
    }
    void timerCallback() override {
        if(stopping()){if(exit)exit();return;}
        if(scanning&&scan.tick()){
            scanning=false;
            if(scan.found.empty())say(uiText("Tidak ada efek VST3 yang dapat digunakan. Periksa file dan arsitektur x64.","No usable VST3 effects. Check the file and x64 architecture."),true);
            else {say(String((int)scan.found.size())+uiText(" efek ditemukan | "," effects found | ")+String(scan.failed)+uiText(" gagal"," failed"));pluginMenu();}
        }
        if(pending)publish();
        auto now=Time::getMillisecondCounterHiRes();
        if(!preview){
            if(animation>=0&&!isShowing()){animation=-1;plot.reveal=1;}
            if(animation>=0){
                const float t=std::clamp(float((now-animation)/320.),0.f,1.f);
                plot.reveal=1.f-(1.f-t)*(1.f-t);if(t>=1)animation=-1;
                if(audio.visible.load())plot.repaint();
            }
            const int period=animation>=0?16:scanning||(audio.io&&audio.visible.load())?(session.motion==0?33:session.motion==1?50:100):320;
            if(period!=getTimerInterval())startTimer(period);
        }
        if(voicePage && voicePage->stop.isEnabled() && (!audio.listen.enabled || audio.listen.error || !audio.io)){
            voicePage->stop.onClick();
            voicePage->hint.setText(uiText("Tes berhenti. Periksa mic dan headphone.","Test stopped. Check microphone and headphones."),dontSendNotification);
        }
        if(now-lastCheck>=2000||listChanged){
            lastCheck=now;
            bool lost=wantsAudio&&(!audio.io||audio.bad.load()||!audio.io->isPlaying()||audio.blocks.load()==checkpoint);
            bool refreshList=listChanged||lost;checkpoint=audio.blocks.load();
            if(refreshList||resolveMonitor()!=monitorEndpoint)devices();
            if(session.followSystem&&session.light==Desktop::getInstance().isDarkModeActive())setTheme(!session.light);
            bool cableDefault=false;
            if(audio.type&&wantsAudio&&session.cable.isNotEmpty()&&audio.io){
                auto outs=audio.type->getDeviceNames(false);int n=audio.type->getDefaultDeviceIndex(false);
                cableDefault=n>=0&&n<outs.size()&&outs[n]==session.cable;
            }
            if(cableDefault){wantsAudio=false;reopen();say(uiText("Audio dihentikan. Ubah output Windows dari kabel ke speaker atau headphone.","Audio stopped. Switch Windows playback from the cable to speakers or headphones."),true);}
            else if(lost||(wantsAudio&&(!audio.type||!audio.type->getDeviceNames(true).contains(session.mic)||
                (session.cable.isNotEmpty()&&!audio.type->getDeviceNames(false).contains(session.cable)))))reopen();
            if(audio.listen.error){audio.listen.enabled=false;audio.listen.error=false;left.monitor.setToggleState(false,dontSendNotification);
                Stream::closeDevice(audio.monitor);audio.listen.error=false;if(audio.clip.state>=Clip::PlayA)audio.clip.state=Clip::Ready;say(uiText("Monitor terputus. Pilih ulang headphone.","Monitor disconnected. Reselect headphones."),true);}
            for(auto& slot:audio.rack.slots)if(slot.failed)say(uiText("VST3 gagal diproses. Lepas plugin dari rantai.","VST3 processing failed. Remove the plugin."),true);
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
    // Responsive Bento: devices at left, spectrum and chain side by side on
    // large screens; compact stacked workspace stays usable at high DPI.
    int split()const{return getWidth()<1000?218:getWidth()<1300?248:280;}
    void paint(Graphics& g)override{
        using namespace colour;
        g.fillAll(base);
        const int preset=left.presets.getSelectedId();
        auto tint=preset==0?accent:preset%2?cyan:violet;
        g.setGradientFill(ColourGradient(tint.withAlpha(.13f),0.f,0.f,tint.withAlpha(0.f),float(getWidth())*.78f,float(getHeight()),true));
        g.fillRect(0,0,getWidth(),meters.getY());
        title(g,{16,0,135,54},"XandMe EQ",21,true);
        const bool active=audio.io&&audio.io->isPlaying();
        const int islandWidth=bypass.getRight()-148+4;
        Rectangle<int> island(148,3,islandWidth,48);
        glass(g,island.toFloat(),rail,24);
        g.setColour(active?tint:muted);g.fillEllipse(162.f,23.f,8.f,8.f);
        title(g,island.withTrimmedLeft(32).withTrimmedRight(96),
            (preset?left.presets.getText():uiText("Kustom","Custom"))+(active?"  /  ON":"  /  OFF"),15,true);
        glass(g,bandCard.toFloat(),rail,26);
        title(g,{chainCard.getX()+8,chainCard.getY(),std::max(0,voiceButton.getX()-chainCard.getX()-12),48},
            String(uiText("Filter","Filters"))+"  /  "+String(cfg.count),20,true);
    }
    void resized()override{
        if(voicePage)voicePage->setBounds(getLocalBounds());
        const int w=getWidth(),h=getHeight(),x=split()+20,r=w-20,width=r-x;
        const int top=64,bottom=h-60,available=bottom-top,statusY=bottom-29;
        meters.setBounds(0,bottom,w,60);
        start.setBounds(w/2-82,bottom+6,164,48);
        sidebar.setBounds(14,top,split()-14,available>=724?available:Left::visibleHeight(available));
        left.setSize(sidebar.getWidth()-(sidebar.getHeight()<724?10:0),724);
        auto head=Rectangle<int>(12,3,w-24,48);
        mode.setBounds(head.removeFromRight(48));
        for(auto* b:{&help,&more,&undo})b->setBounds(head.removeFromRight(w<930?86:100).reduced(2,0));
        bypass.setBounds(std::min(wantsAudio?408:368,undo.getX()-98),3,88,48);
        status.setBounds(x,statusY,width,26);
        const int rows=std::max(1,(available-135-std::max(105,int(available*.32)))/56);
        const int graphH=available-135-rows*56;
        plot.setBounds(x,top,width,graphH);
        bandCard={x,plot.getBottom()+4,width,52};
        auto knobs=bandCard.reduced(10,2);
        band.setBounds(knobs.removeFromLeft(96));
        const int third=knobs.getWidth()/3;
        hz.setBounds(knobs.removeFromLeft(third));db.setBounds(knobs.removeFromLeft(third));q.setBounds(knobs);
        const int y=bandCard.getBottom()+2;
        chainCard={x,y,width,48+rows*56};
        vst.setBounds(r-86,y,86,48);add.setBounds(r-176,y,86,48);obs.setBounds(r-280,y,100,48);
        bass.setBounds(r-388,y,104,48);
        voiceButton.setBounds(r-524,y,132,48);
        filters.setBounds(x,y+48,width,rows*56);
        list.setSize(std::max(1,width-12),std::max(56,cfg.count*56));
    }
};
}
