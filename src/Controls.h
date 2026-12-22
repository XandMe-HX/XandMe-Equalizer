#pragma once
#include "Widgets.h"
namespace xm {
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
    TextButton editor{"Editor"},up{"Naik"},down{"Turun"},erase{"Hapus"};
    bool plugin=false;
    int id=0;
    Row(){
        grip.setMouseCursor(MouseCursor::DraggingHandCursor);
        for(Component* c:std::array<Component*,7>{&grip,&on,&amount,&editor,&up,&down,&erase})addAndMakeVisible(*c);
        up.setComponentID("up");down.setComponentID("down");erase.setComponentID("del");
        up.setTooltip("Naikkan");down.setTooltip("Turunkan");erase.setTooltip("Hapus filter");
    }
    void resized()override{
        auto r=getLocalBounds().reduced(2,3);
        grip.setBounds(r.removeFromLeft(20));
        erase.setBounds(r.removeFromRight(34).reduced(2,0));
        down.setBounds(r.removeFromRight(34).reduced(2,0));
        up.setBounds(r.removeFromRight(34).reduced(2,0));
        on.setBounds(r.removeFromLeft(std::min(194,r.getWidth()/2)));
        amount.setBounds(r.withSizeKeepingCentre(std::min(360,r.getWidth()),r.getHeight()).reduced(4,0));
        editor.setBounds(r.reduced(6,0));
    }
    void paint(Graphics& g)override{
        if(isMouseOver(true)||grip.offset){
            g.setColour(colour::ink.withAlpha(grip.offset?.13f:.055f));
            g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
        }
    }
    void mouseEnter(const MouseEvent&)override{repaint();}
    void mouseExit(const MouseEvent&)override{repaint();}
    void refresh(const Config& c,String text,bool loaded) {
        plugin=id>=Builtins;
        on.setButtonText(text);on.setToggleState(c.enabled[id]&&loaded,dontSendNotification);
        on.setEnabled(loaded);
        up.setEnabled(c.index(id)>0);down.setEnabled(c.index(id)<c.count-1);
        up.setTitle("Naikkan "+text);down.setTitle("Turunkan "+text);erase.setTitle("Hapus "+text);
        amount.setVisible(!plugin);editor.setVisible(plugin);
        editor.setButtonText(loaded?"Buka editor":"Pilih ulang VST3");
        if(!plugin){
            auto range=ranges[id];
            String label=String(range.name);
            if(id==Eq)label+=" | penguatan";
            if(id==Gate||id==Comp)label+=" | ambang";
            if(id==Agc)label+=" | target";
            setup(amount,label,range.lo,range.hi,range.step," "+String(range.unit));
            amount.setValue(c.value[id],dontSendNotification);
            amount.setEnabled(c.enabled[id]);amount.setDoubleClickReturnValue(true,range.initial);
            amount.setMouseDragSensitivity(250);
            if(id==Denoise)amount.setTooltip("Campuran RNNoise. 100% untuk hasil model penuh. Matikan untuk nyanyian.");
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
                bool loaded=i<Builtins||rack.slots[i-Builtins].fx!=nullptr;
                r.refresh(cfg,i<Builtins?String(ranges[i].name):s.saved[i-Builtins].name,loaded);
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
        if(!cfg.count)title(g,getLocalBounds(),"Belum ada filter. Pilih Tambah filter.");
        for(int i=1;i<cfg.count;++i){
            g.setColour(colour::line.withAlpha(.17f));g.drawHorizontalLine(i*38,0.f,float(getWidth()));
        }
    }
};
struct Left final : Component {
    ComboBox mic,output,phones,presets;
    TextButton route{"Unduh VB-CABLE"},load{"Impor"},save{"Ekspor"},
        rec{"Rekam tes 10 dtk"},a{"A - Asli"},b{"B - Hasil"};
    ToggleButton monitor{"Dengar"};
    TextButton source{"Hasil"};
    Slider volume;
    static int visibleHeight(int available){
        // End a short sidebar between controls. The rest is reachable by scrolling.
        for(int edge:{526,459,420,359,318,259})if(available>=edge)return edge;
        return available;
    }
    Left() {
        mic.setTitle("Mikrofon");output.setTitle("Keluaran virtual");phones.setTitle("Headphone monitor");presets.setTitle("Preset");
        mic.setTextWhenNothingSelected("Pilih mikrofon");phones.setTextWhenNothingSelected("Pilih headphone");
        presets.addItemList(StringArray{"Discord","Gaming","Streaming","Rekaman","Suara pelan","Keyboard renyah","Redam gema","Echo ringan","Bernyanyi","Keyboard natural","Vokal konser"},1);
        presets.setTextWhenNothingSelected("Kustom");
        for(Component* c:std::array<Component*,11>{&mic,&output,&phones,&presets,&route,&load,&save,&rec,&a,&b,&monitor})addAndMakeVisible(*c);
        addAndMakeVisible(volume);addAndMakeVisible(source);
        source.setTooltip("Ganti suara asli atau hasil filter di headphone. Keluaran virtual tetap diproses.");
        setup(volume,"Volume monitor dan tes",1,65,1," %");
        volume.setValue(20,dontSendNotification);
        route.setComponentID("link");
        mic.setTooltip("Pilih mikrofon fisik. Sumber audio desktop disaring.");
        output.setTooltip("CABLE Input meneruskan suara ke CABLE Output. Pilih speaker atau headphone sebagai output Windows.");
        phones.setTooltip("Dengarkan melalui headphone untuk menghindari suara bocor ke mikrofon.");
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
        label(6,"Mikrofon");label(68,"Preset suara");label(135,"Dengar suara sendiri");
        label(262,"Bandingkan suara");label(363,"Keluaran virtual");label(465,"Berkas preset");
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
