#include "Checks.h"
#include <array>
#include <cmath>
#include <utility>
#include <algorithm>
namespace xm {

// A small optional desktop status surface. All drawing and sampling stays on
// JUCE's message thread; only existing atomic peak diagnostics are read.
class LivingIsland final : public Component, private Timer {
    Panel& panel;
    std::function<void()> openMain;
    bool enabled=false, glow=true, reactive=true, robot=true, floating=false;
    int intensity=65, palette=0, motion=1, style=2, side=0;
    float along=.5f, peak=0.f;
    std::array<float,12> peakHistory{};
    bool directPending=false, active=false, bypassed=false, warning=false, hovered=false, dragging=false;
    double lastInteraction=0, phase=0;
    Point<int> dragOrigin, mouseOrigin;
    File prefsFile() const { return home().getChildFile("living-island.txt"); }
    Rectangle<int> safeArea() const {
        if(auto* display=Desktop::getInstance().getDisplays().getPrimaryDisplay())return display->userArea;
        return {0,0,1024,768};
    }
    void load() {
        auto file=prefsFile();
        if(!file.existsAsFile()||file.getSize()>2048)return;
        auto lines=StringArray::fromLines(file.loadFileAsString());
        if(lines.size()<12||lines[0]!="XANDME_ISLAND_1")return;
        enabled=lines[1]=="1";glow=lines[2]=="1";reactive=lines[3]=="1";robot=lines[4]=="1";floating=lines[5]=="1";
        intensity=jlimit(0,100,lines[6].getIntValue());palette=jlimit(0,6,lines[7].getIntValue());
        motion=jlimit(0,2,lines[8].getIntValue());style=jlimit(0,2,lines[9].getIntValue());side=jlimit(0,3,lines[10].getIntValue());
        const auto position=lines[11].getFloatValue();along=std::isfinite(position)?jlimit(0.f,1.f,position):.5f;
    }
    void save() {
        StringArray lines;lines.add("XANDME_ISLAND_1");
        for(bool value:{enabled,glow,reactive,robot,floating})lines.add(value?"1":"0");
        for(int value:{intensity,palette,motion,style,side})lines.add(String(value));
        lines.add(String(along,5));(void)prefsFile().replaceWithText(lines.joinIntoString("\n")+"\n");
    }
    void dock() {
        const auto area=safeArea();const int gap=floating?8:0;
        const bool vertical=side==1||side==3;
        const int w=vertical?54:(hovered&&!dragging?250:192),h=vertical?158:56;
        const int x=side==1?area.getRight()-w-gap:side==3?area.getX()+gap:
            jlimit(area.getX(),std::max(area.getX(),area.getRight()-w),area.getX()+roundToInt(along*float(area.getWidth())-w*.5f));
        const int y=side==0?area.getY()+gap:side==2?area.getBottom()-h-gap:
            jlimit(area.getY(),std::max(area.getY(),area.getBottom()-h),area.getY()+roundToInt(along*float(area.getHeight())-h*.5f));
        setBounds(x,y,w,h);
    }
    std::pair<Colour,Colour> glowColours() const {
        if(palette==0){
            if(warning)return {Colour(0xff9e153e),Colour(0xffff4550)};
            if(active&&!bypassed&&reactive)return {Colour(0xff00ac7e),Colour(0xff6ff09e)};
        }
        switch(palette){
            case 2:return {Colour(0xff00dfbe),Colour(0xff0079ff)};
            case 3:return {Colour(0xffff8e33),Colour(0xffdc4093)};
            case 4:return {Colour(0xff00ac7e),Colour(0xff6ff09e)};
            case 5:return {Colour(0xff6d6f7a),Colour(0xffe6e7f0)};
            case 6:return {Colour(0xff9e153e),Colour(0xffff4550)};
            default:return {Colour(0xff0099ff),Colour(0xff6f2fff)};
        }
    }
    Colour leftGlow{0xff0099ff},rightGlow{0xff6f2fff};
    double nextBlink=0,blinkStart=-1;
    float envelope=0;
    void timerCallback() override {
        if(!enabled||!isVisible())return;
        active=panel.audio.io&&panel.audio.io->isPlaying();
        bypassed=panel.cfg.bypass;
        // The host suppresses visual telemetry while its window is hidden;
        // show a status rather than an unverified/stale audio level.
        const bool meterAvailable=active&&panel.audio.visible.load();
        const float sample=meterAvailable?panel.audio.output.load():0.f;
        peak=std::isfinite(sample)?jlimit(0.f,1.f,sample):0.f;
        directPending=active&&panel.session.directMic&&!panel.audio.directReady.load();
        warning=directPending||panel.audio.bad.load()||(meterAvailable&&peak>=.98f);
        if(meterAvailable){std::move(peakHistory.begin()+1,peakHistory.end(),peakHistory.begin());peakHistory.back()=peak;}
        else peakHistory.fill(0.f);
        const double now=Time::getMillisecondCounterHiRes()*.001;
        const float dt=float(jlimit(0.,1.,now-phase));
        phase=now;
        const bool reduced=panel.session.motion==2;
        if(now>=nextBlink){
            blinkStart=nextBlink==0?-1:now;
            nextBlink=now+2.6+Random::getSystemRandom().nextDouble()*3.1;
        }
        auto target=glowColours();
        float mix=reduced?1.f:1.f-std::exp(-dt*9.f);
        auto ease=[mix](Colour a,Colour b){
            auto c=a.interpolatedWith(b,mix);
            return c==a?b:c;
        };
        leftGlow=ease(leftGlow,target.first);
        rightGlow=ease(rightGlow,target.second);
        envelope+=(peak-envelope)*(1.f-std::exp(-dt*(peak>envelope?24.f:6.f)));
        const int interval=reduced?250:(panel.session.motion==0?33:50);
        if(getTimerInterval()!=interval)startTimer(interval);
        repaint();
    }
    Path silhouette() const {
        Path p;const float w=float(getWidth()),h=float(getHeight());
        if(floating||dragging||side!=0){p.addRoundedRectangle(0,0,w,h,17.f);return p;}
        // Original soft-shoulder contour, with a narrow upper flange.
        p.startNewSubPath(0,0);p.lineTo(w,0);
        p.cubicTo(w-16,0,w-18,8,w-18,20);
        p.lineTo(w-18,h-14);p.quadraticTo(w-18,h,w-34,h);
        p.lineTo(34,h);p.quadraticTo(18,h,18,h-14);
        p.lineTo(18,20);p.cubicTo(18,8,16,0,0,0);p.closeSubPath();return p;
    }
    String stateText() const {
        if(panel.audio.bad.load())return uiText("Audio bermasalah","Audio error");
        if(directPending)return uiText("APO belum siap","APO not ready");
        if(warning)return uiText("Peak tinggi","High peak");
        if(!active)return uiText("Mic berhenti","Mic stopped");
        if(bypassed)return "Bypass";
        if(panel.session.directMic&&(!panel.audio.visible.load()||!reactive))return uiText("Direct Mic siap","Direct Mic ready");
        if(!panel.audio.visible.load())return uiText("Mic aktif","Mic active");
        if(reactive)return String(Decibels::gainToDecibels(std::max(peak,.00001f),-100.f),1)+" dBFS";
        return uiText("Mic aktif","Mic active");
    }
    void paint(Graphics& g) override {
        auto path=silhouette();Graphics::ScopedSaveState clip(g);g.reduceClipRegion(path);
        g.fillAll(Colour(0xff08090d));const float w=float(getWidth()),h=float(getHeight());
        if(glow&&intensity>0){
            auto a=leftGlow,b=rightGlow;
            const float pulse=panel.session.motion==2||motion==0?1.f:float(.84+.16*std::sin(phase*2.0));
            const float level=reactive&&active&&panel.audio.visible.load()?(.55f+.45f*envelope):1.f;
            // Layered, clipped gradient: no blur of external windows.
            for(int i=0;i<12;++i){
                const float t=float(i+1)/12.f;
                const float alpha=t*t*float(intensity)*.01f*pulse*level;
                const float offset=motion==2&&panel.session.motion!=2?float(.13*std::sin(phase*2+t*4)):0.f;
                ColourGradient gradient(a.withAlpha(alpha),w*offset,h,b.withAlpha(alpha),w+w*offset,h,false);
                g.setGradientFill(gradient);g.fillRect(0.f,h-19.f+19.f*float(i)/12.f,w,2.f);
            }
        }
        const bool vertical=side==1||side==3;
        const bool showFace=robot&&style!=1;
        const bool showInfo=style!=0||!showFace;
        float cx=vertical?w*.5f:(showFace&&showInfo?w*.28f:w*.5f);
        float cy=vertical?h*.38f:h*.43f;
        if(showFace){
            const bool sleepy=!active&&!hovered&&Time::getMillisecondCounterHiRes()-lastInteraction>25000.;
            const float t=float(jlimit(0.,1.,(phase-blinkStart)/.21));
            const float lid=panel.session.motion==2?0.f:std::sin(t*MathConstants<float>::pi);
            const float eyeH=sleepy?2.f:2.f+(warning?15.f:active?9.f:12.f)*(1.f-lid*lid);
            g.setColour(Colours::white);
            for(float offset:{-9.f,9.f})g.fillRoundedRectangle(cx+offset-3,cy-eyeH*.5f,6,eyeH,3);
            if(warning||sleepy){g.setFont(11.f);g.drawText(warning?"!":"Z",int(cx+14),int(cy-14),13,15,Justification::centred);}
            else if(active&&!bypassed&&!warning){
                Path smile;smile.startNewSubPath(cx-5,cy+12);smile.quadraticTo(cx,cy+18,cx+5,cy+12);
                g.strokePath(smile,PathStrokeType(1.5f));
            }else g.fillRoundedRectangle(cx-4,cy+11,8,2,1);
        }
        if(showInfo){
            g.setColour(Colours::white.withAlpha(.90f));g.setFont(vertical?10.f:12.f);
            Rectangle<int> box=vertical?Rectangle<int>(3,int(h*.61f),int(w)-6,36):
                Rectangle<int>(showFace?int(w*.46f):18,5,showFace?int(w*.48f):int(w)-36,int(h)-12);
            const bool graph=hovered&&!vertical&&active&&reactive&&panel.audio.visible.load();
            auto textBox=graph?box.withTrimmedBottom(13):box;
            g.drawFittedText(stateText(),textBox,Justification::centred,vertical?2:1);
            if(graph){g.setColour(Colours::white.withAlpha(.65f));const float dx=float(box.getWidth())/12.f;
                for(size_t i=0;i<peakHistory.size();++i){const float bar=2.f+10.f*peakHistory[i];g.fillRoundedRectangle(float(box.getX())+dx*float(i),float(box.getBottom())-bar, std::max(1.f,dx-3.f),bar,1.2f);}}

        }
    }
public:
    LivingIsland(Panel& p,std::function<void()> open):panel(p),openMain(std::move(open)){
        setOpaque(false);setWantsKeyboardFocus(false);setName("XandMe Living Island");
        lastInteraction=Time::getMillisecondCounterHiRes();load();setEnabledOverlay(enabled,false);
    }
    ~LivingIsland() override {stopTimer();removeFromDesktop();}
    bool shown() const {return enabled;}
    void setEnabledOverlay(bool value,bool persist=true){
        enabled=value;
        if(enabled){
            if(!isOnDesktop())addToDesktop(ComponentPeer::windowIsTemporary|ComponentPeer::windowIgnoresKeyPresses);
            setAlwaysOnTop(true);dock();setVisible(true);startTimer(100);timerCallback();
        }else{stopTimer();setVisible(false);if(isOnDesktop())removeFromDesktop();}
        if(persist)save();
    }
    void addOptions(PopupMenu& menu) {
        PopupMenu colourMode,displayMode,animation,amount,position;
        menu.addItem(100,"Living Island",true,enabled);
        menu.addItem(101,"Liquid Glow",true,glow);menu.addItem(102,"Audio reactive",true,reactive);
        menu.addItem(103,"Robot expressions",true,robot);menu.addItem(104,"Floating style",true,floating);
        const char* names[]={"Adaptive","Aurora","Neon","Sunset","Emerald","Monochrome","Crimson"};
        for(int i=0;i<7;++i)colourMode.addItem(110+i,names[i],true,palette==i);
        const char* modes[]={"Robot","Information","Hybrid"};const char* anim[]={"Static","Breathing","Wave"};
        for(int i=0;i<3;++i){displayMode.addItem(120+i,modes[i],true,style==i);animation.addItem(130+i,anim[i],true,motion==i);}
        for(int i:{0,25,50,65,75,100})amount.addItem(200+i,String(i)+"%",true,intensity==i);
        const char* edges[]={"Top","Right","Bottom","Left"};
        for(int i=0;i<4;++i)position.addItem(150+i,edges[i],true,side==i);
        menu.addSubMenu("Glow colour",colourMode);menu.addSubMenu("Display mode",displayMode);
        menu.addSubMenu("Glow animation",animation);menu.addSubMenu("Glow intensity",amount);
        menu.addSubMenu("Dock edge",position);menu.addItem(160,"Reset Living Island");
    }
    void applyOption(int id){
        if(id==100){setEnabledOverlay(!enabled);return;}
        if(id==101)glow=!glow;else if(id==102)reactive=!reactive;else if(id==103)robot=!robot;else if(id==104)floating=!floating;
        else if(id>=110&&id<117)palette=id-110;else if(id>=120&&id<123)style=id-120;else if(id>=130&&id<133)motion=id-130;
        else if(id>=150&&id<154){side=id-150;along=.5f;}
        else if(id==160){glow=reactive=robot=true;floating=false;intensity=65;palette=0;motion=1;style=2;side=0;along=.5f;}
        else if(id>=200&&id<=300)intensity=id-200;else return;
        save();if(enabled)dock();repaint();
    }
    void mouseEnter(const MouseEvent&) override {hovered=true;lastInteraction=Time::getMillisecondCounterHiRes();if(!dragging&&panel.session.motion!=2)dock();}
    void mouseExit(const MouseEvent&) override {hovered=false;if(!dragging)dock();}
    void mouseDown(const MouseEvent& e) override {
        lastInteraction=Time::getMillisecondCounterHiRes();
        if(e.mods.isPopupMenu())return;
        dragOrigin=getPosition();mouseOrigin=e.getScreenPosition();dragging=false;
    }
    void mouseDrag(const MouseEvent& e) override {
        if(e.mods.isPopupMenu()||e.getDistanceFromDragStart()<7)return;
        dragging=true;auto point=dragOrigin+e.getScreenPosition()-mouseOrigin;
        auto area=safeArea();setTopLeftPosition(jlimit(area.getX(),std::max(area.getX(),area.getRight()-getWidth()),point.x),
            jlimit(area.getY(),std::max(area.getY(),area.getBottom()-getHeight()),point.y));
    }
    void mouseUp(const MouseEvent& e) override {
        if(e.mods.isPopupMenu()){
            PopupMenu menu;menu.addItem(1,"Open Equalizer");addOptions(menu);
            menu.showMenuAsync(PopupMenu::Options(),[p=Component::SafePointer<LivingIsland>(this)](int id){if(!p)return;if(id==1)p->openMain();else p->applyOption(id);});
            return;
        }
        if(dragging){
            dragging=false;auto a=safeArea();auto p=e.getScreenPosition();
            const int distances[]={std::abs(p.y-a.getY()),std::abs(p.x-a.getRight()),std::abs(p.y-a.getBottom()),std::abs(p.x-a.getX())};
            side=int(std::min_element(distances,distances+4)-distances);
            along=jlimit(0.f,1.f,(side==1||side==3)?float(p.y-a.getY())/std::max(1,a.getHeight()):float(p.x-a.getX())/std::max(1,a.getWidth()));
            dock();save();return;
        }
        if(openMain)openMain();
    }
};

class Window final : public DocumentWindow {
public:
    Panel* panel=nullptr;
    std::unique_ptr<LivingIsland> island;
    Window():DocumentWindow("XandMe Equalizer  " XM_VERSION,colour::base,allButtons) {
        setUsingNativeTitleBar(true);setResizable(true,true);setResizeLimits(800,398,4096,2304);
        setIcon(trayLogo());
        panel=new Panel;
        setContentOwned(panel,false);
        auto area=Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
        centreWithSize(std::min(1180,area.getWidth()-24),std::min(770,area.getHeight()-44));
        panel->hide=[this]{conceal();};
        panel->exit=[]{JUCEApplication::quit();};
        panel->keyOK=registerKey([this]{panel->toggle();},unsigned(panel->session.bypassKey));
        panel->bindBypass=[this](int key){
            if(registerKey([this]{panel->toggle();},unsigned(key))){panel->keyOK=true;return true;}
            panel->keyOK=registerKey([this]{panel->toggle();},unsigned(panel->session.bypassKey));return false;
        };
        island=std::make_unique<LivingIsland>(*panel,[this]{restore();});
        if(!panel->keyOK)panel->say(uiText("Pintasan bypass sedang dipakai. Gunakan tombol Bypass.","Bypass shortcut in use. Use the Bypass button."),true);
    }
    void conceal(){panel->audio.visible=false;setVisible(false);}
    void restore(){setMinimised(false);panel->audio.visible=true;setVisible(true);toFront(true);panel->activity();}
    void closeButtonPressed() override{
        if(panel&&panel->session.closeToTray){conceal();return;}
        if(panel){panel->audio.visible=false;panel->wantsAudio=false;panel->scan.cancel();panel->audio.stop();}
        JUCEApplication::quit();
    }
    void minimiseButtonPressed() override{setMinimised(true);}
    void minimisationStateChanged(bool mini) override{
        DocumentWindow::minimisationStateChanged(mini);if(panel)panel->audio.visible=!mini&&isVisible();
    }
};
struct Tray final : SystemTrayIconComponent {
    Window& window;
    explicit Tray(Window& w):window(w){setIconImage(trayLogo(),{});setIconTooltip(uiText("XandMe Equalizer | Klik untuk buka","XandMe Equalizer | Click to open"));}
    void mouseUp(const MouseEvent& e)override{
        if(!e.mods.isPopupMenu()){window.restore();return;}
        PopupMenu m;m.addItem(1,uiText("Buka XandMe","Open XandMe"));m.addItem(2,"Bypass",true,window.panel->cfg.bypass);m.addItem(3,uiText("Keluar","Exit"));
        if(window.island){PopupMenu options;window.island->addOptions(options);m.addSubMenu("Living Island",options);}
        m.showMenuAsync(PopupMenu::Options(),[p=Component::SafePointer<Window>(&window)](int action){
            if(!p)return;
            if(action==1)p->restore();
            if(action==2)p->panel->toggle();
            if(action==3)JUCEApplication::quit();
            if(action>=100&&p->island)p->island->applyOption(action);
        });
    }
};
class Application final : public JUCEApplication {
    Theme theme;
    std::unique_ptr<Window> window;
    std::unique_ptr<Tray> tray;
    std::unique_ptr<Measurement> bench;
    std::unique_ptr<PluginWorker> pluginWorker;
    bool ownsMarker=false;
public:
    const String getApplicationName() override {return "XandMe Equalizer";}
    const String getApplicationVersion() override {return XM_VERSION;}
    bool moreThanOneInstanceAllowed() override {return true;} // the same binary is used for isolated probes
    void initialise(const String&) override {
        auto args=getCommandLineParameterArray();
        LookAndFeel::setDefaultLookAndFeel(&theme);
        if(args.size()==2&&args[0]=="--plugin-worker"){pluginWorker=std::make_unique<PluginWorker>();if(!pluginWorker->begin(args[1])){setApplicationReturnValue(31);quit();}return;}
        if(args.size()>0&&args[0]=="--quit"){setApplicationReturnValue(requestStop()?0:11);quit();return;}
        if(args.size()==3&&(args[0]=="--measure-realtek"||args[0]=="--measure-synthetic")){
            bench=std::make_unique<Measurement>(File(args[1].unquoted()),args[0]=="--measure-realtek",std::clamp(args[2].getIntValue(),10,1800));
            bench->begin();return;
        }
        if(!args.contains("--check")&&!home().createDirectory().wasOk()){setApplicationReturnValue(10);quit();return;}
        if(args.size()==3&&args[0]=="--probe") {
            auto result=probe(args[1].unquoted(),File(args[2].unquoted()));
            setApplicationReturnValue(result);quit();return;
        }
        if(args.size()==3&&args[0]=="--verify-plugin"){
            auto result=verifyPlugin(File(args[1].unquoted()),File(args[2].unquoted()));
            setApplicationReturnValue(result);quit();return;
        }
        if(args.size()==2&&args[0]=="--check"){
            setApplicationReturnValue(visualCheck(File(args[1].unquoted())));quit();return;
        }
        if(!firstProcess()){quit();return;}
        auto marker=home().getChildFile("running.marker");
        const bool interrupted=marker.existsAsFile();
        ownsMarker=marker.replaceWithText(XM_VERSION " session active\n");
        {Session preferences;if(preferences.load(Session::settings(),true))englishUI=preferences.english;}
        window=std::make_unique<Window>();tray=std::make_unique<Tray>(*window);
        if(interrupted)window->panel->say(uiText("Sesi sebelumnya berakhir tanpa penutupan normal. Audio belum dinyalakan.","Previous session did not close normally. Audio has not started."),true);
        if(args.contains("--tray"))window->conceal();
        else{
            window->restore();
            window->panel->entrance();
        }
    }
    void systemRequestedQuit() override {if(window)quit();else if(bench)bench->closeButtonPressed();else quit();}
    void shutdown() override {
        cleanup();pluginWorker.reset();bench.reset();tray.reset();window.reset();
        if(ownsMarker)home().getChildFile("running.marker").deleteFile();
        LookAndFeel::setDefaultLookAndFeel(nullptr);
    }
};
}
START_JUCE_APPLICATION(xm::Application)
