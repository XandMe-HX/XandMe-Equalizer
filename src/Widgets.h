#pragma once
#include "State.h"
#include "Platform.h"
#include "Lucide.h"
#include "MotionCurve.h"

namespace xm {
namespace colour {
inline Colour base{0xff0c0c0d},rail{0xff151516},field{0xff242425},ink{0xfff6f6f6},muted{0xffb4b4b6},
    line{0xff808082},amber{0xffeec479},red{0xffff8585};
inline void palette(bool light){
    base=Colour(light?0xfffafafa:0xff0c0c0d);rail=Colour(light?0xffefeff0:0xff151516);
    field=Colour(light?0xffffffff:0xff242425);ink=Colour(light?0xff121213:0xfff6f6f6);
    muted=Colour(light?0xff525255:0xffb4b4b6);line=Colour(light?0xff717174:0xff808082);
    amber=Colour(light?0xff924905:0xffeec479);red=Colour(light?0xffb42024:0xffff8585);
}
}
inline Image logo(){int size=0;const auto* ptr=logoBytes(size);return ptr?ImageCache::getFromMemory(ptr,size):Image{};}
inline Image trayLogo(){int size=0;const auto* ptr=trayBytes(size);return ptr?ImageCache::getFromMemory(ptr,size):Image{};}
inline Image headerMark(){return logo().getClippedImage({0,64,256,128});}
inline Font font(float size=15.f,bool bold=false){return Font(FontOptions("Segoe UI",size,bold?Font::bold:Font::plain));}
inline void glass(Graphics& g,Rectangle<float> r,Colour body,float radius,bool focus=false){
    if(r.isEmpty())return;
    const auto top=body.interpolatedWith(Colours::white,.075f);
    g.setGradientFill(ColourGradient(top,r.getX(),r.getY(),body,r.getX(),r.getBottom(),false));
    g.fillRoundedRectangle(r,radius);
    g.setGradientFill(ColourGradient(colour::line.withAlpha(.48f),r.getX(),r.getY(),
                                      colour::line.withAlpha(.21f),r.getX(),r.getBottom(),false));
    if(focus)g.setColour(colour::ink);
    g.drawRoundedRectangle(r,radius,focus?1.7f:1.f);
}
struct Theme final : LookAndFeel_V4 {
    Glyphs glyphs,invertedGlyphs;
    bool premiumMotion=false;
    Theme(){setDefaultSansSerifTypefaceName("Segoe UI");apply(false);}
    void apply(bool light){
        using namespace colour;
        palette(light);glyphs.load(light);invertedGlyphs.load(!light);
        setColour(AlertWindow::backgroundColourId,rail);
        setColour(AlertWindow::textColourId,ink);
        setColour(AlertWindow::outlineColourId,line);
        setColour(TooltipWindow::textColourId,ink);
        setColour(TooltipWindow::backgroundColourId,rail);
        setColour(TooltipWindow::outlineColourId,line);
        setColour(TextEditor::backgroundColourId,field);
        setColour(TextEditor::textColourId,ink);
        setColour(TextEditor::highlightColourId,line.withAlpha(.4f));
        setColour(TextEditor::highlightedTextColourId,ink);
        setColour(ResizableWindow::backgroundColourId,base);
        setColour(ScrollBar::thumbColourId,line);
        setColour(Label::textColourId,ink);
        setColour(TextButton::buttonColourId,field);
        setColour(TextButton::buttonOnColourId,ink);
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::textColourOnId,base);
        setColour(ComboBox::textColourId,ink);
        setColour(ComboBox::backgroundColourId,field);
        setColour(ComboBox::outlineColourId,line);
        setColour(ComboBox::arrowColourId,muted);
        setColour(PopupMenu::backgroundColourId,rail);
        setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,ink);
        setColour(PopupMenu::highlightedTextColourId,base);
        setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
        setColour(Slider::textBoxTextColourId,ink);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(Slider::trackColourId,ink);
        setColour(Slider::thumbColourId,ink);
        setColour(Slider::backgroundColourId,line);
        setColour(ToggleButton::textColourId,ink);
        setColour(ToggleButton::tickColourId,ink);
        setColour(ToggleButton::tickDisabledColourId,line);
        setColour(TextEditor::focusedOutlineColourId,ink);
    }
    Font getTextButtonFont(TextButton&,int) override{return font(14.8f,true);}
    Font getComboBoxFont(ComboBox&) override{return font(15);}
    Font getPopupMenuFont() override{return font(14.f);}
    void drawPopupMenuBackground(Graphics& g,int w,int h)override{
        g.fillAll(colour::rail);
        glass(g,Rectangle<float>(0,0,float(w),float(h)).reduced(1),colour::rail,10);
    }
    void drawPopupMenuItem(Graphics& g,const Rectangle<int>& area,bool separator,bool active,bool highlighted,
                           bool ticked,bool submenu,const String& text,const String& shortcut,
                           const Drawable* icon,const Colour* overrideColour)override{
        using namespace colour;
        if(separator){g.setColour(line.withAlpha(.35f));g.drawHorizontalLine(area.getCentreY(),float(area.getX()+10),float(area.getRight()-10));return;}
        auto row=area.reduced(5,2);
        if(highlighted&&active){g.setColour(ink.withAlpha(.12f));g.fillRoundedRectangle(row.toFloat(),8);}
        auto c=(overrideColour?*overrideColour:ink).withMultipliedAlpha(active?1.f:.38f);
        auto iconArea=row.removeFromLeft(27).reduced(4);
        if(icon)icon->drawWithin(g,iconArea.toFloat(),RectanglePlacement::centred,active?1.f:.35f);
        else if(ticked)glyphs.paint(g,10,float(iconArea.getCentreX()),float(iconArea.getCentreY()),active?1.f:.35f);
        if(submenu){auto arrow=row.removeFromRight(15);float x=float(arrow.getCentreX()),y=float(arrow.getCentreY());g.setColour(c);g.drawLine(x-2,y-4,x+2,y,1.5f);g.drawLine(x+2,y,x-2,y+4,1.5f);}
        g.setFont(getPopupMenuFont());g.setColour(c);
        if(shortcut.isNotEmpty()){
            int width=std::min(juce::roundToInt(float(row.getWidth())*.45f),120);
            auto keys=row.removeFromRight(width);g.setColour(muted.withMultipliedAlpha(active?1.f:.38f));g.drawFittedText(shortcut,keys,Justification::centredRight,1);g.setColour(c);
        }
        g.drawFittedText(text,row.reduced(3,0),Justification::centredLeft,1);
    }
    void drawComboBox(Graphics& g,int w,int h,bool down,int,int,int,int,ComboBox& box)override{
        using namespace colour;
        glass(g,box.getLocalBounds().toFloat().reduced(1),down?field.interpolatedWith(ink,.09f):field,13,box.hasKeyboardFocus(true));
        float x=w-16.f,y=h*.5f;
        g.setColour(muted);g.drawLine(x-4,y-2,x,y+2,1.5f);g.drawLine(x,y+2,x+4,y-2,1.5f);
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour& bg,bool hover,bool down) override{
        using namespace colour;
        auto r=b.getLocalBounds().toFloat().reduced(1);
        const bool focus=b.hasKeyboardFocus(true);
        if(b.getComponentID()=="transport"){
            auto surface=down?r.reduced(2):r;
            g.setColour(ink);g.fillRoundedRectangle(surface,surface.getHeight()*.5f);
            if(hover||focus){
                if(premiumMotion&&hover&&!down){
                    auto x=float(std::clamp(b.getMouseXYRelative().x,0,b.getWidth()));
                    g.setGradientFill(ColourGradient(base.withAlpha(.16f),x,surface.getCentreY(),base.withAlpha(0.f),x+70.f,surface.getCentreY(),true));
                    g.fillRoundedRectangle(surface,surface.getHeight()*.5f);
                }
                g.setColour(base.withAlpha(focus?1.f:.34f));
                g.drawRoundedRectangle(surface.reduced(3),surface.getHeight()*.5f-3,1.3f);
            }
            return;
        }
        if(b.getComponentID().isNotEmpty()&&b.getComponentID()!="import"&&b.getComponentID()!="export"&&!hover&&!down&&!focus&&!b.getToggleState())return;
        auto fill=bg.interpolatedWith(b.getToggleState()||bg==ink?base:ink,down?.15f:hover?.08f:0.f);
        if(bg==ink||b.getToggleState()){
            g.setColour(fill);g.fillRoundedRectangle(down?r.reduced(2):r,16);
            if(focus){g.setColour(base);g.drawRoundedRectangle(r.reduced(2),14,1);}
        }else glass(g,r,fill.withMultipliedAlpha(b.isEnabled()?1.f:.48f),15,focus);
    }
    static int settingsIcon(const String& id){
        constexpr int icons[]={3,9,6,12,11,8};
        if(!id.startsWith("pref-tab-")||id.length()!=10)return -1;
        const int index=int(id[9])-'0';return index>=0&&index<6?icons[index]:-1;
    }
    void drawButtonText(Graphics& g,TextButton& b,bool hover,bool down)override{
        auto id=b.getComponentID();
        if(id.startsWith("pref-tab-")){
            const int icon=settingsIcon(id);
            if(icon>=0)(b.getToggleState()?invertedGlyphs:glyphs).paint(g,icon,16,b.getHeight()*.5f+(down?1:0));
            g.setColour(b.getToggleState()?colour::base:colour::ink);g.setFont(font(14,true));
            g.drawFittedText(b.getButtonText(),31,0,b.getWidth()-36,b.getHeight(),Justification::centredLeft,1);return;
        }
        if(id=="import"||id=="export"){
            glyphs.paint(g,id=="import"?13:14,13.f,b.getHeight()*.5f+(down?1:0),b.isEnabled()?.9f:.35f);
            g.setColour(colour::ink.withMultipliedAlpha(b.isEnabled()?1.f:.35f));g.setFont(font(13,true));
            g.drawFittedText(b.getButtonText(),25,0,b.getWidth()-29,b.getHeight(),Justification::centred,1);return;
        }
        if(id=="up"||id=="down"||id=="del"){
            glyphs.paint(g,id=="up"?0:id=="down"?1:2,b.getWidth()*.5f,b.getHeight()*.5f+(down?1:0),b.isEnabled()?(hover?1.f:.76f):.25f);
            return;
        }
        if(b.getButtonText()==uiText("Pengaturan","Settings")||b.getButtonText()==uiText("Urungkan","Undo")||b.getButtonText()=="+ Filter"){
            int i=b.getButtonText()==uiText("Pengaturan","Settings")?3:b.getButtonText()==uiText("Urungkan","Undo")?4:5;
            glyphs.paint(g,i,13,b.getHeight()*.5f,b.isEnabled()?.9f:.34f);
            g.setColour(colour::ink.withAlpha(b.isEnabled()?.96f:.4f));g.setFont(font(13,true));
            g.drawFittedText(i==5?String("Filter"):b.getButtonText(),25,0,b.getWidth()-28,b.getHeight(),Justification::centred,1);
            return;
        }
        if(id=="transport"){
            Graphics::ScopedSaveState state(g);
            const auto pt=b.getMouseXYRelative();
            if(premiumMotion&&hover&&!down&&b.getWidth()>0&&b.getHeight()>0)
                g.addTransform(AffineTransform::translation(MotionCurve::magnet(float(pt.x),float(b.getWidth())),MotionCurve::magnet(float(pt.y),float(b.getHeight()))));
            else if(down)g.addTransform(AffineTransform::translation(0.f,1.f));
            float x=19.f,y=b.getHeight()*.5f;
            g.setColour(colour::base);
            if(b.getButtonText().startsWith(uiText("Mulai","Start"))){
                Path play;play.addTriangle(x-3,y-6,x+6,y,x-3,y+6);g.fillPath(play);
            }else g.fillRoundedRectangle(x-4,y-4,9,9,2);
            g.setFont(font(15,true));
            g.drawText(b.getButtonText(),29,0,b.getWidth()-38,b.getHeight(),Justification::centred,true);
            return;
        }
        if(id!="theme"){
            LookAndFeel_V4::drawButtonText(g,b,hover,down);return;
        }
        float x=b.getWidth()*.5f,y=b.getHeight()*.5f;
        g.setColour((id=="del"&&hover?colour::red:colour::ink).withAlpha(b.isEnabled()?(hover?1.f:.78f):.28f));
        if(id=="theme"){
            if(colour::base.getBrightness()>.5f){
                Path moon;moon.startNewSubPath(x+1,y-8);moon.cubicTo(x-11,y-7,x-9,y+10,x+2,y+7);
                moon.quadraticTo(x+6,y+6,x+7,y+2);moon.cubicTo(x+1,y+4,x-3,y-3,x+1,y-8);
                moon.closeSubPath();g.strokePath(moon,PathStrokeType(1.6f));
            }else{
                g.drawEllipse(x-4,y-4,8,8,1.5f);
                for(int i=0;i<8;++i){auto a=float(i*pi/4);auto dx=std::cos(a),dy=std::sin(a);g.drawLine(x+6*dx,y+6*dy,x+9*dx,y+9*dy,1.4f);}
            }
        }
    }
    void drawToggleButton(Graphics& g,ToggleButton& b,bool hover,bool)override{
        using namespace colour;
        float y=b.getHeight()*.5f;
        const bool on=b.getToggleState();
        g.setColour(on?ink:line.withAlpha(hover?.9f:.6f));g.fillRoundedRectangle(2,y-8,29,16,8);
        g.setColour(on?base:rail);g.fillEllipse(on?17.f:4.f,y-6,12,12);
        g.setColour(b.isEnabled()&&on?ink:muted);g.setFont(font(15));
        g.drawText(b.getButtonText(),40,0,b.getWidth()-41,b.getHeight(),Justification::centredLeft,true);
        if(b.hasKeyboardFocus(true)){g.setColour(ink);g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(1),5,1);}
    }
    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider& s)override{
        using namespace colour;
        float cy=y+h*.5f;
        g.setColour(line.withAlpha(.46f));g.fillRoundedRectangle(float(x),cy-1.5f,float(w),3,1.5f);
        g.setColour(ink.withAlpha(s.isEnabled()?.85f:.24f));g.fillRoundedRectangle(float(x),cy-1.5f,std::max(0.f,pos-x),3,1.5f);
        if(s.hasKeyboardFocus(true)||s.isMouseOverOrDragging()){g.setColour(ink.withAlpha(.2f));g.fillEllipse(pos-9,cy-9,18,18);}
        g.setColour(s.isEnabled()?ink:line);g.fillEllipse(pos-5,cy-5,10,10);
    }
};
inline void title(Graphics& g,Rectangle<int> r,const String& text,float size=15,bool strong=false,
                  Colour c=colour::ink,Justification align=Justification::centredLeft) {
    g.setColour(c);g.setFont(font(size,strong));g.drawText(text,r,align,true);
}
inline void setup(Slider& s,const String& label,double a,double b,double step,const String& suffix,double mid=0) {
    s.setTitle(label);s.setTooltip(label);s.setRange(a,b,step);
    s.setSliderStyle(Slider::LinearHorizontal);s.setTextBoxStyle(Slider::TextBoxRight,false,72,25);
    s.setTextValueSuffix(suffix);
    if(mid>a&&mid<b)s.setSkewFactorFromMidPoint(mid);else s.setSkewFactor(1);
}
struct Graph final : Component {
    Config& config;
    int band=5;
    dsp::FFT fft{11};
    dsp::WindowingFunction<float> window{2048,dsp::WindowingFunction<float>::hann};
    std::array<float,2048> ring{};
    std::array<float,4096> bins{};
    std::array<float,1025> levels{};
    double lastSpectrumMs=0;
    int next=0;
    Path response,spectrum;
    Image chart;
    Colour cachedBase;
    int cachedBand=-1;
    std::vector<float> fftIndex;
    std::array<float,10> handles{};
    float dragGain=0,reveal=1;
    std::function<void()> selected,begin,change;
    explicit Graph(Config& c):config(c){
        setOpaque(true);setTitle(uiText("Respons EQ dan spektrum mikrofon","EQ response and mic spectrum")); setMouseCursor(MouseCursor::CrosshairCursor);
        setDescription(uiText("Pilih band, lalu atur frekuensi, penguatan, dan Q dengan kontrol di bawah.","Choose a band and adjust frequency, gain and Q below."));
    }
    Rectangle<float> area() const {return getLocalBounds().toFloat().reduced(0,2).withTrimmedLeft(38).withTrimmedRight(18).withTrimmedTop(10).withTrimmedBottom(22);}
    float xFor(float hz) const {return area().getX()+std::log10(hz/20.f)*area().getWidth()/3;}
    float yFor(double gain) const {return area().getCentreY()-float(gain)*area().getHeight()/30.f;}
    float freq(float x) const {return std::clamp(20.f*std::pow(1000.f,(x-area().getX())/area().getWidth()),20.f,20000.f);}
    void resized() override{
        auto a=area();fftIndex.clear();
        for(int i=0;i<int(a.getWidth());i+=2)fftIndex.push_back(freq(a.getX()+i)*2048/rate);
        spectrum.preallocateSpace(int(fftIndex.size())*3+12);rebuild();
    }
    void rebuild(){
        cachedBand=-1;response.clear();auto a=area();if(a.isEmpty())return;
        std::array<Biquad,10> filters;
        for(int i=0;i<10;++i) filters[i].set(Eq,config.bands[i]);
        auto curve=[&](float hz){
            double db=config.value[Eq];
            for(auto& q:filters) db+=q.dbAt(hz);
            return yFor(config.active(Eq)?std::clamp(db,-15.,15.):0.);
        };
        for(int i=0;i<10;++i)handles[i]=curve(config.bands[i].hz);
        for(int i=0;i<=int(a.getWidth());i+=2){
            float y=curve(freq(a.getX()+i));
            if(!i)response.startNewSubPath(a.getX(),y);else response.lineTo(a.getX()+i,y);
        }
        repaint();
    }
    void update(Stream& s) {
        Block data;int n=0;
        while(n<24&&s.scope.pop(data)){for(float x:data){ring[next]=x;next=(next+1)%2048;}++n;}
        if(!n)return;
        bins.fill(0);for(int i=0;i<2048;++i)bins[i]=ring[(next+i)%2048];
        window.multiplyWithWindowingTable(bins.data(),2048);
        fft.performFrequencyOnlyForwardTransform(bins.data(),true);
        const double now=Time::getMillisecondCounterHiRes();
        const float releaseFactor=float(std::exp(-std::max(0.,now-lastSpectrumMs)/210.));
        lastSpectrumMs=now;
        bool changed=false;
        for(int i=0;i<=1024;++i){
            const float magnitude=std::isfinite(bins[i])?std::max(0.f,bins[i]):0.f;
            float level=std::max(levels[i]*releaseFactor,std::clamp((decibels(magnitude/1024)+90)/90,0.f,1.f));
            if(level<.001f)level=0;
            changed|=level!=levels[i];levels[i]=level;
        }
        if(changed)repaint(area().getSmallestIntegerContainer().expanded(2));
    }
    void drawChart(Graphics& g) {
        using namespace colour;
        auto a=area();
        g.fillAll(base);
        auto face=getLocalBounds().toFloat().reduced(1);
        glass(g,face,rail,17);
        auto glow=ColourGradient(ink.withAlpha(.105f),xFor(config.bands[band].hz),0,ink.withAlpha(0.f),xFor(config.bands[band].hz),float(getHeight()),true);
        g.setGradientFill(glow);g.fillRoundedRectangle(face,17);
        for(int v:{-12,0,12}){
            float y=yFor(v);g.setColour(v==0?line.withAlpha(.65f):line.withAlpha(.23f));
            g.drawHorizontalLine(int(y),a.getX(),a.getRight());
            title(g,{3,int(y)-9,30,18},(v>0?"+":"")+String(v),13,false,muted,Justification::centredRight);
        }
        for(int h:{20,50,100,200,500,1000,2000,5000,10000,20000}){
            float x=xFor(float(h));g.setColour(line.withAlpha(.22f));
            g.drawVerticalLine(int(x),a.getY(),a.getBottom());
            title(g,{int(x)-18,int(a.getBottom()),36,20},h>=1000?String(h/1000)+"k":String(h),13,false,muted,Justification::centred);
        }
        Path fill(response);
        fill.lineTo(a.getRight(),a.getBottom());fill.lineTo(a.getX(),a.getBottom());fill.closeSubPath();
        g.setGradientFill(ColourGradient(ink.withAlpha(.12f),0,a.getCentreY(),ink.withAlpha(0.f),0,a.getBottom(),false));
        g.fillPath(fill);
        g.setColour(config.active(Eq)?ink:muted);g.strokePath(response,PathStrokeType(2.f));
        for(int i=0;i<10;++i){
            auto b=config.bands[i];float x=xFor(b.hz),y=handles[i];
            g.setColour(i==band?ink:rail);g.fillEllipse(x-5,y-5,10,10);
            g.setColour(config.active(Eq)?ink:muted);g.drawEllipse(x-5,y-5,10,10,2);
            if(i==band){g.drawEllipse(x-8,y-8,16,16,1);g.setColour(ink.withAlpha(.15f));g.fillEllipse(x-11,y-11,22,22);}
        }
    }
    void paint(Graphics& g) override{
        using namespace colour;
        auto a=area();
        if(a.isEmpty()){g.fillAll(base);return;}
        // Only the spectrum changes when the microphone is running.
        float scale=std::clamp(g.getInternalContext().getPhysicalPixelScaleFactor(),1.f,2.f);
        int w=int(std::ceil(scale*getWidth())),h=int(std::ceil(scale*getHeight()));
        if(!chart.isValid()||chart.getWidth()!=w||chart.getHeight()!=h||cachedBand!=band||cachedBase!=base){
            if(chart.getWidth()!=w||chart.getHeight()!=h)chart=Image(Image::RGB,w,h,true);
            if(!chart.isValid()){drawChart(g);return;}
            Graphics layer(chart);
            layer.addTransform(AffineTransform::scale(scale));drawChart(layer);
            cachedBand=band;cachedBase=base;
        }
        if(reveal<1){g.fillAll(base);g.reduceClipRegion(0,0,int(getWidth()*reveal),getHeight());}
        g.drawImageTransformed(chart,AffineTransform::scale(1.f/scale));
        if(std::none_of(levels.begin(),levels.end(),[](float v){return v>0;}))return;
        spectrum.clear();spectrum.startNewSubPath(a.getX(),a.getBottom());
        float x=a.getX();
        for(float k:fftIndex){
            int j=int(k);
            float y=levels[j]+(k-j)*(levels[j+1]-levels[j]);
            spectrum.lineTo(x,a.getBottom()-a.getHeight()*y);x+=2;
        }
        g.setColour(ink.withAlpha(.65f));
        g.strokePath(spectrum,PathStrokeType(1.2f));
        spectrum.lineTo(a.getRight(),a.getBottom());spectrum.closeSubPath();
        g.setGradientFill(ColourGradient(ink.withAlpha(.39f),0,a.getY(),ink.withAlpha(.045f),0,a.getBottom(),false));
        g.fillPath(spectrum);
    }
    void mouseDown(const MouseEvent& e)override{
        float distance=1.e9f;
        for(int i=0;i<10;++i){
            auto b=config.bands[i];
            auto d=e.position.getDistanceFrom(Point<float>(xFor(b.hz),handles[i]));
            if(d<distance){distance=d;band=i;}
        }
        dragGain=config.bands[band].gain;selected();begin();repaint();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(!config.active(Eq))return;
        auto& b=config.bands[band];b.hz=std::round(freq(e.position.x));
        float gain=dragGain-30.f*e.getDistanceFromDragStartY()/area().getHeight();
        b.gain=std::clamp(std::round(gain*10.f)*.1f,-15.f,15.f);
        change();
    }
};
struct Meters final : Component {
    float in=0,out=0;
    String info;
    bool pet=true,animate=motionEnabled();
    void cat(Graphics& g,float x,float y){
        using namespace colour;
        float talk=animate?std::clamp((decibels(out)+55.f)/39.f,0.f,1.f):0.f;
        y-=talk*2;
        Path ears;
        ears.addTriangle(x-15,y-3,x-14,y-16,x-4,y-8);
        ears.addTriangle(x+15,y-3,x+14,y-16,x+4,y-8);
        g.setColour(ink);g.fillPath(ears);g.fillRoundedRectangle(x-15,y-9,30,23,10);
        g.setColour(rail);
        for(float dx:{-7.f,7.f})g.fillEllipse(x+dx-1.6f,y-2,3.2f,5.f);
        if(talk>.05f)g.fillEllipse(x-3,y+4,6,2+6*talk);
        else {g.drawLine(x-3,y+5,x,y+7,1.4f);g.drawLine(x,y+7,x+3,y+5,1.4f);}
    }
    void paint(Graphics& g) override {
        using namespace colour;
        g.fillAll(rail);g.setColour(line.withAlpha(.32f));g.drawHorizontalLine(0,0.f,float(getWidth()));
        const int w=getWidth(),mid=w/2,span=mid-112;
        int offset=pet?64:18;
        if(pet)cat(g,32.f,29.f);
        auto bar=[&](int x,int len,float value,String name){
            float db=decibels(value);
            title(g,{x,6,84,20},name,14,true);
            title(g,{x+len-80,6,80,20},(db<=-90?String("-inf"):String(db,1))+" dB",14,false,muted,Justification::centredRight);
            for(int i=0;i<60;++i){
                g.setColour(i>=db+60?line.withAlpha(.3f):i>=57?red:i>=48?amber:ink);
                g.fillRoundedRectangle(x+i*len/60.f,32.f,len/60.f-1.f,8.f,1.f);
            }
        };
        bar(offset,span-offset,in,uiText("Masuk","Input"));
        bar(mid+112,span-18,out,uiText("Keluar","Output"));
        title(g,{mid+112,41,span-18,17},info,12,false,muted,Justification::centredRight);
        title(g,{offset,41,span-offset,17},"XandMe Equalizer   /   " XM_VERSION,12,false,muted);
    }
};
}
