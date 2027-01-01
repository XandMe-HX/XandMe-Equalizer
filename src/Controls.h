#pragma once
#include "Widgets.h"
namespace xm {
struct SmoothPane final : Viewport,private juce::Timer {
    bool animate=true;
    int target=0,lastY=0;
    void mouseWheelMove(const MouseEvent& event,const MouseWheelDetails& wheel) override {
        if(!animate||wheel.isSmooth||!wheel.deltaY||!getViewedComponent()||event.mods.isCtrlDown()){
            stopTimer();Viewport::mouseWheelMove(event,wheel);return;
        }
        lastY=getViewPositionY();
        if(!isTimerRunning())target=lastY;
        target=std::clamp(target-roundToInt(240*wheel.deltaY),0,std::max(0,getViewedComponent()->getHeight()-getViewHeight()));
        startTimer(16);
    }
    void timerCallback() override {
        if(!animate||!isShowing()||getViewPositionY()!=lastY||!getViewedComponent()){stopTimer();return;}
        int delta=target-lastY;
        if(std::abs(delta)<4){setViewPosition(0,target);stopTimer();return;}
        setViewPosition(0,lastY+roundToInt(delta*.32f));
        if(lastY==getViewPositionY())stopTimer();
        lastY=getViewPositionY();
    }
};
struct Grip final : Component {
    std::function<void(int)> move;
    void paint(Graphics& g)override{
        g.setColour(colour::muted);
        for(int x:{6,11})for(int y:{-5,0,5})g.fillEllipse(float(x),getHeight()*.5f+y,2.6f,2.6f);
    }
    int offset=0;
    void mouseDrag(const MouseEvent& e) override {
        int distance=e.getDistanceFromDragStartY();
        offset=juce::roundToInt(distance/48.f);if(auto* parent=getParentComponent())parent->repaint();
    }
    void mouseUp(const MouseEvent& e) override {offset=0;if(e.mouseWasDraggedSinceMouseDown())move(e.getDistanceFromDragStartY());if(auto* p=getParentComponent())p->repaint();}
};
struct Row final : Component {
    Grip grip;
    ToggleButton on;
    Slider amount;
    TextButton editor{"Editor"},up{uiText("Naik","Up")},down{uiText("Turun","Down")},erase{uiText("Hapus","Remove")};
    bool plugin=false,spotlight=false;
    void mouseMove(const MouseEvent&)override{if(spotlight)repaint();}
    int id=0;
    Row(){
        grip.setMouseCursor(MouseCursor::DraggingHandCursor);
        for(Component* c:std::array<Component*,7>{&grip,&on,&amount,&editor,&up,&down,&erase})addAndMakeVisible(*c);
        up.setComponentID("up");down.setComponentID("down");erase.setComponentID("del");
        up.setTooltip(uiText("Naikkan","Move up"));down.setTooltip(uiText("Turunkan","Move down"));erase.setTooltip(uiText("Hapus filter","Remove filter"));
    }
    void resized()override{
        auto r=getLocalBounds().reduced(2,0);
        grip.setBounds(r.removeFromLeft(20));
        erase.setBounds(r.removeFromRight(48));
        down.setBounds(r.removeFromRight(48));
        up.setBounds(r.removeFromRight(48));
        on.setBounds(r.removeFromLeft(std::min(194,r.getWidth()/2)));
        amount.setBounds(r.withSizeKeepingCentre(std::min(360,r.getWidth()),r.getHeight()).reduced(4,0));
        if(!plugin&&(id==Gate||id==VoicePitch)){auto e=r.removeFromRight(std::min(94,r.getWidth()/3));editor.setBounds(e.reduced(3,5));amount.setBounds(r.reduced(4,0));}else editor.setBounds(r.reduced(6,0));
    }
    void paint(Graphics& g)override{
        g.setColour(colour::field.withAlpha(isMouseOver(true)?.76f:.22f));g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1,1),14.f);
        if(isMouseOver(true)||grip.offset){
            g.setColour(colour::accent.withAlpha(grip.offset?.17f:.08f));
            g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
            if(spotlight){
                float x=float(getMouseXYRelative().x);
                g.setGradientFill(ColourGradient(colour::accent.withAlpha(.13f),x,16,colour::accent.withAlpha(0.f),x+145,16,true));
                g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
            }
        }
    }
    void mouseEnter(const MouseEvent&)override{repaint();}
    void mouseExit(const MouseEvent&)override{repaint();}
    void refresh(const Config& c,String text,bool loaded) {
        plugin=id>=Builtins;
        if(id==VoicePitch&&text==filterLabel(id))text=uiText("Voice Changer","Voice Changer");
        on.setButtonText(text);on.setTooltip(text);on.setTitle(text);
        on.setToggleState(c.enabled[id]&&loaded,dontSendNotification);
        on.setEnabled(loaded);
        up.setEnabled(c.index(id)>0);down.setEnabled(c.index(id)<c.count-1);
        up.setTitle(uiText("Naikkan ","Move up ")+text);down.setTitle(uiText("Turunkan ","Move down ")+text);erase.setTitle(uiText("Hapus ","Remove ")+text);
        amount.setVisible(!plugin);editor.setVisible(plugin||id==Gate||id==VoicePitch);
        editor.setButtonText(id==Gate||id==VoicePitch?uiText("Atur","Settings"):loaded?uiText("Buka editor","Open editor"):uiText("Pilih ulang VST3","Reselect VST3"));
        if(!plugin){
            auto range=ranges[id];
            String label=String(filterLabel(id));
            if(id==Eq)label+=uiText(" | penguatan"," | gain");
            if(id==Gate||id==Comp)label+=uiText(" | ambang"," | threshold");
            if(id==Agc)label+=" | target";
            setup(amount,label,range.lo,range.hi,range.step," "+String(range.unit));
            amount.setValue(c.value[id],dontSendNotification);
            amount.setEnabled(c.enabled[id]);amount.setDoubleClickReturnValue(true,range.initial);
            amount.setMouseDragSensitivity(180);
            amount.setScrollWheelEnabled(false);amount.setPopupMenuEnabled(false);
            if(id==Gate)amount.setTooltip(uiText("Ambang buka: lebih tinggi menutup suara pelan; Atur untuk Hold dan Release.","Open threshold: higher blocks quiet sound; Settings for hold and release."));
            if(id==Denoise)amount.setTooltip(uiText("Campuran RNNoise. 100% untuk hasil model penuh. Matikan untuk nyanyian.","RNNoise mix. 100% uses the full model output. Turn off for singing."));
        }
    }
};
struct FilterList final : Component {
    std::array<Row,Max> rows;
    Config& cfg;
    std::function<void()> remember,changed,adjust;
    std::function<void(int)> edit,remove;
    explicit FilterList(Config& c):cfg(c){
        for(int id=0;id<Max;++id){
            auto& r=rows[id];r.id=id;addChildComponent(r);
            r.on.onClick=[this,id]{remember();cfg.enabled[id]=rows[id].on.getToggleState();changed();};
            r.amount.onDragStart=[this]{remember();};
            r.amount.onValueChange=[this,id]{
                auto& s=rows[id].amount;if(!s.isMouseButtonDown())remember();
                if(id==Gate){const float close=std::max(-95.f,cfg.value[id]-cfg.gateHysteresis);cfg.gateHysteresis=std::clamp(float(s.getValue())-close,0.f,70.f);}
                cfg.value[id]=float(s.getValue());adjust();
            };
            r.editor.onClick=[this,id]{edit(id);};
            r.up.onClick=[this,id]{shift(id,-1);};
            r.down.onClick=[this,id]{shift(id,1);};
            r.grip.move=[this,id](int pixels){shift(id,juce::roundToInt(pixels/56.f));};
            r.erase.onClick=[this,id]{remove(id);};
        }
    }
    void shift(int id,int delta) {
        int old=cfg.index(id);if(old<0)return;
        int dest=std::clamp(old+delta,0,cfg.count-1);
        if(old==dest)return;
        remember();
        for(int i=old;i!=dest;){int j=i+(dest>old?1:-1);std::swap(cfg.order[i],cfg.order[j]);i=j;}
        changed();
    }
    void resized()override{
        for(int n=0;n<cfg.count;++n)rows[cfg.order[n]].setBounds(0,n*56,getWidth(),56);
    }
    void refresh(const Session& s,const Rack& rack) {
        for(auto& r:rows) {
            int i=r.id;bool present=cfg.index(i)>=0;
            r.setVisible(present);
            if(present){
                bool loaded=i<Builtins||rack.slots[i-Builtins].fx!=nullptr;
                r.refresh(cfg,s.labels[i].isNotEmpty()?s.labels[i]:i<Builtins?String(filterLabel(i)):s.saved[i-Builtins].name,loaded);
            }
        }
        setSize(getWidth(),std::max(56,cfg.count*56));resized();repaint();
    }
    void paintOverChildren(Graphics& g)override{
        for(int n=0;n<cfg.count;++n)if(int delta=rows[cfg.order[n]].grip.offset){
            int dest=std::clamp(n+delta,0,cfg.count-1);
            int y=std::clamp((dest+(delta>0?1:0))*56,1,getHeight()-1);
            g.setColour(colour::ink);g.fillRect(0,y-1,getWidth(),2);
        }
    }
    void paint(Graphics& g)override{
        if(!cfg.count)title(g,getLocalBounds(),uiText("Belum ada filter. Pilih Tambah filter.","No filters. Select + Filter."));
        for(int i=1;i<cfg.count;++i){
            g.setColour(colour::line.withAlpha(.17f));g.drawHorizontalLine(i*56,0.f,float(getWidth()));
        }
    }
};
struct Left final : Component {
    ComboBox mic,output,phones,presets;
    TextButton route{uiText("Unduh VB-CABLE","Get VB-CABLE")},load{uiText("Impor","Import")},save{uiText("Ekspor","Export")},
        rec{uiText("Rekam tes 10 dtk","Record 10 s")},a{uiText("A - Asli","A - Raw")},b{uiText("B - Hasil","B - Filtered")};
    ToggleButton monitor{uiText("Dengar","Listen")};
    TextButton source{uiText("Hasil","Filtered")};
    Slider volume;
    static int visibleHeight(int available){
        // End a short sidebar between controls. The rest is reachable by scrolling.
        for(int edge:{724,606,554,474,420,342,290,238,158})if(available>=edge)return edge;
        return available;
    }
    Left() {
        mic.setTitle(uiText("Mikrofon","Microphone"));output.setTitle(uiText("Keluaran virtual","Virtual output"));phones.setTitle(uiText("Headphone monitor","Monitor headphones"));presets.setTitle("Preset");
        mic.setTextWhenNothingSelected(uiText("Pilih mikrofon","Select microphone"));phones.setTextWhenNothingSelected(uiText("Pilih headphone","Select headphones"));
        presets.addItemList(StringArray{"Discord","Gaming","Streaming",uiText("Rekaman","Recording"),uiText("Suara pelan","Quiet speech"),uiText("Keyboard renyah","Crisp keyboard"),uiText("Redam gema","Reduce echo"),uiText("Echo ringan","Light echo"),uiText("Bernyanyi","Singing"),uiText("Keyboard natural","Natural keyboard"),uiText("Vokal konser","Live vocal")},1);
        presets.setTextWhenNothingSelected(uiText("Kustom","Custom"));
        for(Component* c:std::array<Component*,11>{&mic,&output,&phones,&presets,&route,&load,&save,&rec,&a,&b,&monitor})addAndMakeVisible(*c);
        addAndMakeVisible(volume);addAndMakeVisible(source);
        source.setTooltip(uiText("Ganti suara asli atau hasil filter di headphone. Keluaran virtual tetap diproses.","Switch headphone playback between raw and filtered. Virtual output stays processed."));
        setup(volume,uiText("Volume monitor dan tes","Monitor and test volume"),1,65,1," %");
        volume.setValue(20,dontSendNotification);
        route.setComponentID("link");
        mic.setTooltip(uiText("Pilih mikrofon fisik. Sumber audio desktop disaring.","Select a physical microphone. Desktop sources are excluded."));
        output.setTooltip(uiText("CABLE Input meneruskan suara ke CABLE Output. Pilih speaker atau headphone sebagai output Windows.","CABLE Input sends to CABLE Output. Keep Windows playback on speakers or headphones."));
        phones.setTooltip(uiText("Dengarkan melalui headphone untuk menghindari suara bocor ke mikrofon.","Use headphones to prevent feedback."));
        int order=1;
        for(Component* c:std::array<Component*,12>{&mic,&presets,&phones,&monitor,&volume,&rec,&a,&b,&output,&route,&load,&save})
            c->setExplicitFocusOrder(order++);
        setSize(224,724);
    }
    void paint(Graphics& g) override{
        glass(g,getLocalBounds().toFloat().reduced(1),colour::rail,26);
        auto label=[&](int y,String s){int icon=y==6?7:y==164?6:y==84?8:-1;
            if(icon>=0)if(auto* theme=dynamic_cast<Theme*>(&getLookAndFeel()))theme->glyphs.paint(g,icon,21,float(y+11),.85f);
            int x=icon>=0?36:12;title(g,{x,y,getWidth()-x-8,22},s,14,true,colour::muted);};
        label(6,uiText("Mikrofon","Microphone"));label(84,uiText("Preset suara","Voice preset"));label(164,uiText("Dengar suara sendiri","Monitor your voice"));
        label(346,uiText("Bandingkan suara","Compare audio"));label(478,uiText("Keluaran virtual","Virtual output"));label(610,uiText("Berkas preset","Preset files"));
        title(g,{12,310,58,22},"Volume",14,false,colour::muted);

    }
    void resized()override{
        int x=12,w=getWidth()-24;
        auto full=[&](Component& c,int y){c.setBounds(x,y,w,48);};
        auto pair=[&](Component& l,Component& r,int y){
            int half=(w-8)/2;l.setBounds(x,y,half,48);r.setBounds(x+half+8,y,half,48);
        };
        full(mic,30);full(presets,108);
        full(phones,188);monitor.setBounds(x,240,w-72,48);source.setBounds(x+w-68,240,68,48);volume.setBounds(x+52,292,w-52,48);
        full(rec,370);pair(a,b,422);
        full(output,502);full(route,554);pair(load,save,634);
    }
};
}
