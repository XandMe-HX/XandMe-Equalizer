#pragma once
#include "State.h"
#include "Platform.h"


namespace xm {
namespace colour {
inline const Colour base{0xff10141c},rail{0xff191f2b},field{0xff242e40},ink{0xfff0f4f9},muted{0xffb0bdce},
    mint{0xff61e6bf},line{0xff8395ab},amber{0xfff9be66},red{0xffff838b};
}
inline Image logo(){int size=0;const auto* ptr=logoBytes(size);return ptr?ImageCache::getFromMemory(ptr,size):Image{};}
// Preserve the original ICO for Windows. Render the white wordmark on the sidebar colour.
inline Image headerMark(){
    auto src=logo();if(!src.isValid())return {};
    Image out(Image::ARGB,src.getWidth(),src.getHeight(),true);
    Image::BitmapData pixels(out,Image::BitmapData::writeOnly);
    for(int y=0;y<src.getHeight();++y)for(int x=0;x<src.getWidth();++x){
        auto c=src.getPixelAt(x,y);
        pixels.setPixelColour(x,y,Colours::white.withAlpha(c.getBrightness()*c.getFloatAlpha()));
    }
    return out;
}
inline Font font(float size=15.f,bool bold=false){return Font(FontOptions("Segoe UI",size,bold?Font::bold:Font::plain));}
struct Theme final : LookAndFeel_V4 {
    Theme(){
        using namespace colour;
        setDefaultSansSerifTypefaceName("Segoe UI");
        setColour(ResizableWindow::backgroundColourId,base);
        setColour(ScrollBar::thumbColourId,line);
        setColour(Label::textColourId,ink);
        setColour(TextButton::buttonColourId,field);
        setColour(TextButton::buttonOnColourId,mint);
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::textColourOnId,base);
        setColour(ComboBox::textColourId,ink);
        setColour(ComboBox::backgroundColourId,field);
        setColour(ComboBox::outlineColourId,line);
        setColour(ComboBox::arrowColourId,muted);
        setColour(PopupMenu::backgroundColourId,rail);
        setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,mint);
        setColour(PopupMenu::highlightedTextColourId,base);
        setColour(Slider::textBoxBackgroundColourId,field);
        setColour(Slider::textBoxTextColourId,ink);
        setColour(Slider::textBoxOutlineColourId,line);
        setColour(Slider::trackColourId,mint);
        setColour(Slider::thumbColourId,mint);
        setColour(Slider::backgroundColourId,line);
        setColour(ToggleButton::textColourId,ink);
        setColour(ToggleButton::tickColourId,mint);
        setColour(ToggleButton::tickDisabledColourId,line);
        setColour(TextEditor::focusedOutlineColourId,mint);
    }
    Font getTextButtonFont(TextButton&,int) override{return font(15,true);}
    Font getComboBoxFont(ComboBox&) override{return font();}
    void drawButtonBackground(Graphics& g,Button& b,const Colour& bg,bool hover,bool down) override{
        auto r=b.getLocalBounds().toFloat().reduced(1);
        g.setColour(bg.withMultipliedBrightness(down?.8f:hover?1.2f:1.f).withMultipliedAlpha(b.isEnabled()?1.f:.6f));
        g.fillRoundedRectangle(r,6);
        const bool focus=b.hasKeyboardFocus(true);
        g.setColour(focus?colour::mint:colour::line.withAlpha(b.isEnabled()?1.f:.45f));
        g.drawRoundedRectangle(r,6,focus?2.f:1.f);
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
    int next=0;
    Path response;
    std::array<float,10> handles{};
    float dragGain=0;
    std::function<void()> selected,begin,change;
    explicit Graph(Config& c):config(c){
        setTitle("Respons EQ dan spektrum mikrofon"); setMouseCursor(MouseCursor::CrosshairCursor);
        setDescription("Pilih band, lalu atur frekuensi, penguatan, dan Q dengan kontrol di bawah.");
    }
    Rectangle<float> area() const {return getLocalBounds().toFloat().reduced(0,2).withTrimmedLeft(38).withTrimmedRight(18).withTrimmedTop(10).withTrimmedBottom(22);}
    float xFor(float hz) const {return area().getX()+std::log10(hz/20.f)*area().getWidth()/3;}
    float yFor(double gain) const {return area().getCentreY()-float(gain)*area().getHeight()/30.f;}
    float freq(float x) const {return std::clamp(20.f*std::pow(1000.f,(x-area().getX())/area().getWidth()),20.f,20000.f);}
    void resized() override{rebuild();}
    void rebuild(){
        response.clear();auto a=area();if(a.isEmpty())return;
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
        for(int i=0;i<=1024;++i)levels[i]=std::max(levels[i]*.87f,std::clamp((decibels(bins[i]/1024)+90)/90,0.f,1.f));
        repaint();
    }
    void paint(Graphics& g) override{
        using namespace colour;
        auto a=area();if(a.isEmpty())return;
        g.setColour(rail);g.fillRoundedRectangle(getLocalBounds().toFloat(),6);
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
        Path spectrum;spectrum.startNewSubPath(a.getX(),a.getBottom());
        for(int i=0;i<int(a.getWidth());i+=2){
            float x=a.getX()+i;float k=freq(x)*2048/rate;int j=int(k);
            float y=levels[j]+(k-j)*(levels[j+1]-levels[j]);
            spectrum.lineTo(x,a.getBottom()-a.getHeight()*y);
        }
        spectrum.lineTo(a.getRight(),a.getBottom());spectrum.closeSubPath();
        g.setColour(mint.withAlpha(.18f));g.fillPath(spectrum);
        g.setColour(config.active(Eq)?mint:muted);g.strokePath(response,PathStrokeType(2.f));
        for(int i=0;i<10;++i){
            auto b=config.bands[i];float x=xFor(b.hz),y=handles[i];
            g.setColour(i==band?mint:rail);g.fillEllipse(x-5,y-5,10,10);
            g.setColour(config.active(Eq)?mint:muted);g.drawEllipse(x-5,y-5,10,10,2);
            if(i==band)g.drawEllipse(x-8,y-8,16,16,1);
        }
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
    void paint(Graphics& g) override{
        using namespace colour;
        g.fillAll(rail);int w=getWidth();int last=w<980?190:248;
        auto bar=[&](int y,float value,String name){
            float db=decibels(value);int start=92,len=w-last-start-86;
            title(g,{16,y-5,76,20},name,14,true);
            for(int i=0;i<60;++i){
                g.setColour(i>=db+60?field:i>=57?red:i>=48?amber:mint);
                g.fillRect(float(start+i*len/60),float(y),float(len/60-1),9.f);
            }
            title(g,{w-last-82,y-6,76,20},(db<=-90?String("-inf"):String(db,1))+" dB",14,false,muted,Justification::centredRight);
        };
        bar(11,in,"Masuk");bar(33,out,"Keluar");
        title(g,{w-last,4,last-12,40},info,13,false,muted,Justification::centredRight);
    }
};
}
