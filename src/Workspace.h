#pragma once
namespace xm {
class Workspace final : public Component, private Timer {
public:
    Panel engine;
private:
    bool studio=false;
    std::array<Image,3> scenes;
    OwnedArray<TextButton> presets;
    TextButton homeButton{"SONELIS"}, studioButton{"Studio EQ"}, voice{"Voice Changer"};
    TextButton transport, bypass{"Bypass"}, compare{"A/B"}, monitor{"Monitor"};
    Slider volume;
    Viewport shelf;
    Component row;
    int scene() const {return std::max(0,engine.left.presets.getSelectedItemIndex())%3;}
    void setStudio(bool value){
        studio=value;
        engine.setVisible(value);
        for(Component* item:std::array<Component*,8>{&studioButton,&voice,&transport,&bypass,&compare,&monitor,&volume,&shelf})
            item->setVisible(!value);
        homeButton.setButtonText(value?"Beranda SONELIS":"SONELIS");
        resized();repaint();
    }
    void timerCallback() override{
        if(studio||!isShowing())return;
        const auto setLabel=[](TextButton& button,const String& text){
            if(button.getButtonText()!=text)button.setButtonText(text);
        };
        setLabel(transport,engine.wantsAudio?"Henti audio":"Mulai audio");
        setLabel(compare,engine.session.rawMonitor?"A / Asli":"B / Hasil");
        bypass.setToggleState(engine.cfg.bypass,dontSendNotification);
        monitor.setToggleState(engine.left.monitor.getToggleState(),dontSendNotification);
        if(!volume.isMouseButtonDown())volume.setValue(engine.left.volume.getValue(),dontSendNotification);
        for(int i=0;i<presets.size();++i)presets[i]->setToggleState(engine.left.presets.getSelectedItemIndex()==i,dontSendNotification);
        repaint(0,getHeight()-74,getWidth(),74);
    }
public:
    Workspace(){
        const auto dir=File::getSpecialLocation(File::currentExecutableFile).getParentDirectory().getChildFile("landscapes");
        for(int i=0;i<3;++i)scenes[i]=ImageFileFormat::loadFrom(dir.getChildFile("scene-"+String(i)+".jpg"));
        addChildComponent(engine);
        for(Component* item:std::array<Component*,9>{&homeButton,&studioButton,&voice,&transport,&bypass,&compare,&monitor,&volume,&shelf})
            addAndMakeVisible(*item);
        shelf.setViewedComponent(&row,false);shelf.setScrollBarsShown(false,true);
        for(int i=0;i<engine.left.presets.getNumItems();++i){
            auto* b=presets.add(new TextButton(engine.left.presets.getItemText(i)));
            row.addAndMakeVisible(b);
            b->onClick=[this,i]{engine.left.presets.setSelectedItemIndex(i,sendNotificationSync);timerCallback();repaint();};
        }
        homeButton.onClick=[this]{setStudio(false);};
        studioButton.onClick=[this]{setStudio(true);};
        voice.onClick=[this]{setStudio(true);engine.openVoiceStudio();};
        transport.onClick=[this]{engine.start.triggerClick();};
        bypass.onClick=[this]{engine.bypass.triggerClick();};
        compare.onClick=[this]{engine.setRawMonitor(!engine.session.rawMonitor);};
        monitor.onClick=[this]{engine.left.monitor.triggerClick();};
        volume.setRange(engine.left.volume.getMinimum(),engine.left.volume.getMaximum(),1);
        volume.setTextBoxStyle(Slider::TextBoxRight,false,44,22);
        volume.setTextValueSuffix("%"); volume.setTitle("Volume monitor");
        volume.onValueChange=[this]{engine.left.volume.setValue(volume.getValue(),sendNotificationSync);};
        setStudio(false);timerCallback();transport.setButtonText("Mulai audio");startTimerHz(8);
    }
    ~Workspace() override {stopTimer();shelf.setViewedComponent(nullptr,false);}
    void resized() override{
        auto area=getLocalBounds();homeButton.setBounds(16,6,148,34);
        if(studio){engine.setBounds(area.withTrimmedTop(46));return;}
        studioButton.setBounds(getWidth()-280,6,120,34);voice.setBounds(getWidth()-152,6,136,34);
        int x=getWidth()/14,y=int(getHeight()*.48);
        transport.setBounds(x,y,134,40);bypass.setBounds(x+142,y,90,40);compare.setBounds(x+240,y,100,40);
        shelf.setBounds(x,int(getHeight()*.68),getWidth()-2*x,int(getHeight()*.17));
        int card=std::max(108,getWidth()/9);
        row.setSize(card*presets.size(),std::max(28,shelf.getHeight()-16));
        for(int i=0;i<presets.size();++i)presets[i]->setBounds(i*card,0,card-8,row.getHeight());
        volume.setBounds(getWidth()/2-92,getHeight()-57,184,36);
        monitor.setBounds(getWidth()/2+100,getHeight()-57,85,36);
    }
    void paint(Graphics& g) override{
        g.fillAll(colour::base);
        if(studio)return;
        const auto area=getLocalBounds().toFloat();
        if(scenes[scene()].isValid())g.drawImage(scenes[scene()],area,RectanglePlacement::fillDestination);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(.82f),0,0,Colours::black.withAlpha(.20f),area.getWidth(),0,false));
        g.fillRect(area);
        const int x=getWidth()/14,h=getHeight();
        auto text=[&](String s,int y,int height,float size){
            g.setColour(Colours::white);g.setFont(FontOptions(size,Font::bold));g.drawFittedText(s,x,y,getWidth()-2*x,height,Justification::centredLeft,1);
        };
        text("PRESET AKTIF",int(h*.13),26,15);
        text("Mode",int(h*.2),int(h*.12),h*.104f);
        text(engine.left.presets.getSelectedId()?engine.left.presets.getText():"Kustom",int(h*.31),int(h*.13),h*.104f);
        text("Preset mikrofon",int(h*.60),int(h*.07),24);
        auto dock=getLocalBounds().removeFromBottom(68).reduced(16,3);
        glass(g,dock.toFloat(),colour::rail,26);
        text("Masuk  "+String(decibels(engine.audio.input.load()),1)+" dBFS",h-60,40,15);
        g.drawFittedText("Keluar  "+String(decibels(engine.audio.output.load()),1)+" dBFS",getWidth()-x-170,h-60,170,40,Justification::centredRight,1);
    }
};
}
