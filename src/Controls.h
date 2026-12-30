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
        offset=juce::roundToInt(distance/38.f);if(auto* parent=getParentComponent())parent->repaint();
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
        auto r=getLocalBounds().reduced(2,3);
        grip.setBounds(r.removeFromLeft(20));
        erase.setBounds(r.removeFromRight(34).reduced(2,0));
        down.setBounds(r.removeFromRight(34).reduced(2,0));
        up.setBounds(r.removeFromRight(34).reduced(2,0));
        on.setBounds(r.removeFromLeft(std::min(184,r.getWidth()/2)));
        amount.setBounds(r.withWidth(std::min(320,r.getWidth())).reduced(4,0));
        editor.setBounds(r.reduced(6,0));
    }
    void paint(Graphics& g)override{
        auto card=getLocalBounds().toFloat().reduced(1.f,2.f);
        const bool lit=on.getToggleState();
        g.setColour(colour::ink.withAlpha(lit?.052f:.018f));
        g.fillRoundedRectangle(card,8.f);
        g.setColour(colour::line.withAlpha(lit?.33f:.16f));
        g.drawRoundedRectangle(card,8.f,1.f);
        if(lit){g.setColour(colour::ink.withAlpha(.65f));g.fillRoundedRectangle(2.f,card.getCentreY()-6.f,2.f,12.f,1.f);}
        if(isMouseOver(true)||grip.offset){
            g.setColour(colour::ink.withAlpha(grip.offset?.13f:.055f));
            g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
            if(grip.offset){g.setColour(colour::ink.withAlpha(.8f));g.fillRoundedRectangle(18.f,grip.offset<0?1.f:float(getHeight()-3),float(getWidth()-26),2.f,1.f);}
            if(spotlight){
                float x=float(getMouseXYRelative().x);
                g.setGradientFill(ColourGradient(colour::ink.withAlpha(.085f),x,16,colour::ink.withAlpha(0.f),x+145,16,true));
                g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
            }
        }
    }
    void mouseEnter(const MouseEvent&)override{repaint();}
    void mouseExit(const MouseEvent&)override{repaint();}
    void refresh(const Config& c,String text,bool loaded) {
        plugin=id>=Builtins;
        on.setButtonText(text);on.setToggleState(c.enabled[id]&&loaded,dontSendNotification);
        on.setEnabled(loaded);
        up.setEnabled(c.index(id)>0);down.setEnabled(c.index(id)<c.count-1);
        up.setTitle(uiText("Naikkan ","Move up ")+text);down.setTitle(uiText("Turunkan ","Move down ")+text);erase.setTitle(uiText("Hapus ","Remove ")+text);
        amount.setVisible(!plugin);editor.setVisible(plugin);
        editor.setButtonText(loaded?uiText("Buka editor","Open editor"):uiText("Pilih ulang VST3","Reselect VST3"));
        if(!plugin){
            const int kind=c.kind(id);auto range=ranges[kind];
            String label=String(filterLabel(kind));
            if(kind==Eq3)label+=uiText(" | klik kanan untuk tiga band"," | right-click to edit bands");
            if(id==Eq)label+=uiText(" | penguatan"," | gain");
            if(id==Gate||id==Comp)label+=uiText(" | ambang"," | threshold");
            if(id==Agc)label+=" | target";
            setup(amount,label,range.lo,range.hi,range.step," "+String(range.unit));
            amount.setValue(c.value[id],dontSendNotification);
            amount.setEnabled(c.enabled[id]);amount.setDoubleClickReturnValue(true,range.initial);
            amount.setMouseDragSensitivity(250);
            amount.setScrollWheelEnabled(false);amount.setPopupMenuEnabled(false);
            if(kind==Polarity)amount.setVisible(false);
            amount.setTooltip(String{});
            if(kind==Speex)amount.setTooltip(uiText("Reduksi derau SpeexDSP dalam dB. Biasanya gunakan Speex atau RNNoise, bukan keduanya.","SpeexDSP noise reduction in dB. Usually use Speex or RNNoise, not both."));
            if(kind==Denoise)amount.setTooltip(uiText("Campuran RNNoise. 100% untuk hasil model penuh. Matikan untuk nyanyian.","RNNoise mix. 100% uses the full model output. Turn off for singing."));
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
                cfg.value[id]=float(s.getValue());adjust();
            };
            r.editor.onClick=[this,id]{edit(id);};
            r.up.onClick=[this,id]{shift(id,-1);};
            r.down.onClick=[this,id]{shift(id,1);};
            r.grip.move=[this,id](int pixels){shift(id,juce::roundToInt(pixels/38.f));};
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
        for(int n=0;n<cfg.count;++n)rows[cfg.order[n]].setBounds(0,n*38,getWidth(),38);
    }
    void refresh(const Session& s,const Rack& rack) {
        for(auto& r:rows) {
            int i=r.id;bool present=cfg.index(i)>=0;
            r.setVisible(present);
            if(present){
                bool loaded=i<Builtins||rack.slots[i-Builtins].loaded();
                r.refresh(cfg,s.labels[i].isNotEmpty()?s.labels[i]:i<Builtins?String(filterLabel(cfg.kind(i))):s.saved[i-Builtins].name,loaded);
            }
        }
        setSize(getWidth(),std::max(38,cfg.count*38));resized();repaint();
    }
    void paintOverChildren(Graphics& g)override{
        for(int n=0;n<cfg.count;++n)if(int delta=rows[cfg.order[n]].grip.offset){
            int dest=std::clamp(n+delta,0,cfg.count-1);
            int y=std::clamp((dest+(delta>0?1:0))*38,1,getHeight()-1);
            g.setColour(colour::ink);g.fillRect(0,y-1,getWidth(),2);
        }
    }
    void paint(Graphics& g)override{
        if(!cfg.count)title(g,getLocalBounds(),uiText("Belum ada filter. Pilih Tambah filter.","No filters. Select + Filter."));
        for(int i=1;i<cfg.count;++i){
            g.setColour(colour::line.withAlpha(.17f));g.drawHorizontalLine(i*38,0.f,float(getWidth()));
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
        for(int edge:{526,459,420,359,318,259})if(available>=edge)return edge;
        return available;
    }
    static StringArray factoryNames(){return StringArray{"Discord","Gaming","Streaming",uiText("Rekaman","Recording"),uiText("Suara pelan","Quiet speech"),uiText("Keyboard renyah","Crisp keyboard"),uiText("Redam gema","Reduce echo"),uiText("Echo ringan","Light echo"),uiText("Bernyanyi","Singing"),uiText("Keyboard natural","Natural keyboard"),uiText("Vokal konser","Live vocal"),uiText("Nada tinggi","High pitch"),uiText("Nada rendah","Low pitch"),uiText("Suara dalam","Deep pitch"),uiText("Radio","Radio"),"Robot","Reverb",uiText("Saturasi","Saturation")};}
    Left() {
        mic.setTitle(uiText("Mikrofon","Microphone"));output.setTitle(uiText("Jalur audio","Audio route"));phones.setTitle(uiText("Headphone monitor","Monitor headphones"));presets.setTitle("Preset");
        mic.setTextWhenNothingSelected(uiText("Pilih mikrofon","Select microphone"));phones.setTextWhenNothingSelected(uiText("Pilih headphone","Select headphones"));
        presets.addItemList(factoryNames(),1);
        presets.setTextWhenNothingSelected(uiText("Kustom","Custom"));
        for(Component* c:std::array<Component*,11>{&mic,&output,&phones,&presets,&route,&load,&save,&rec,&a,&b,&monitor})addAndMakeVisible(*c);
        addAndMakeVisible(volume);addAndMakeVisible(source);
        source.setTooltip(uiText("Ganti suara asli atau hasil filter di headphone. Jalur mik tetap diproses.","Switch headphone playback between raw and filtered. The microphone route stays processed."));
        setup(volume,uiText("Volume monitor dan tes","Monitor and test volume"),0,100,1," %");
        volume.setValue(20,dontSendNotification);
        route.setComponentID("link");load.setComponentID("import");save.setComponentID("export");
        mic.setTooltip(uiText("Pilih mikrofon fisik. Sumber audio desktop disaring.","Select a physical microphone. Desktop sources are excluded."));
        output.setTooltip(uiText("Direct Mic memakai APO terpisah. Tes lokal tidak mengirim audio. VB-CABLE opsional.","Direct Mic uses a separately provisioned APO. Local test sends no audio. VB-CABLE is optional."));
        phones.setTooltip(uiText("Dengarkan melalui headphone untuk menghindari suara bocor ke mikrofon.","Use headphones to prevent feedback."));
        int order=1;
        for(Component* c:std::array<Component*,12>{&mic,&presets,&phones,&monitor,&volume,&rec,&a,&b,&output,&route,&load,&save})
            c->setExplicitFocusOrder(order++);
        setSize(224,526);
    }
    void paint(Graphics& g) override{
        g.fillAll(colour::rail);
        auto label=[&](int y,String s){int icon=y==6?7:y==135?6:y==68?8:-1;
            if(icon>=0)if(auto* theme=dynamic_cast<Theme*>(&getLookAndFeel()))theme->glyphs.paint(g,icon,21,float(y+11),.85f);
            int x=icon>=0?36:12;title(g,{x,y,getWidth()-x-8,22},s,14,true,colour::muted);};
        label(6,uiText("Mikrofon","Microphone"));label(68,uiText("Preset suara","Voice preset"));label(135,uiText("Dengar suara sendiri","Monitor your voice"));
        label(262,uiText("Bandingkan suara","Compare audio"));label(363,uiText("Jalur audio","Audio route"));label(465,uiText("Berkas preset","Preset files"));
        title(g,{12,229,58,22},"Volume",14,false,colour::muted);
        for(int y:{128,258,358,458}) {g.setColour(colour::line.withAlpha(.27f));g.drawHorizontalLine(y,12.f,getWidth()-12.f);}
    }
    void resized()override{
        int x=12,w=getWidth()-24;
        auto full=[&](Component& c,int y){c.setBounds(x,y,w,30);};
        auto pair=[&](Component& l,Component& r,int y){
            int half=(w-8)/2;l.setBounds(x,y,half,29);r.setBounds(x+half+8,y,half,29);
        };
        full(mic,30);full(presets,92);
        full(phones,159);monitor.setBounds(x,192,w-72,30);source.setBounds(x+w-68,192,68,30);volume.setBounds(x+52,226,w-52,28);
        full(rec,286);pair(a,b,324);
        full(output,387);full(route,422);pair(load,save,489);
    }
};
}
