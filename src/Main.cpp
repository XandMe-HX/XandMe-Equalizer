#include "Checks.h"
namespace xm {
class Window final : public DocumentWindow {
public:
    Panel* panel=nullptr;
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
        m.showMenuAsync(PopupMenu::Options(),[p=Component::SafePointer<Window>(&window)](int action){
            if(!p)return;
            if(action==1)p->restore();
            if(action==2)p->panel->toggle();
            if(action==3)JUCEApplication::quit();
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
