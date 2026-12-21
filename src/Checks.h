#pragma once
#include "Panel.h"
#include <thread>

namespace xm {
inline int visualCheck(File path) {
    if(!stateChecks())return 30;
    if(!logo().isValid())return 31;
    if(!path.createDirectory().wasOk())return 32;
    auto p=std::make_unique<Panel>(true);
    auto& ui=*p;
    for(int w:{1366,1920})for(int percent:{100,125,150}){
        int h=w==1366?768:1080;
        const float scale=percent/100.f;
        ui.setSize(int(w/scale),int(h/scale)-80); // reserve logical space for the taskbar and title
        if(ui.filters.getBottom()>ui.status.getY()||ui.meters.getY()<ui.status.getBottom()
            ||ui.plot.getBottom()>ui.db.getY()||ui.plot.getWidth()<400||ui.filters.getHeight()<38
            ||ui.undo.getX()<ui.split()+170||ui.hz.getWidth()<110)return 33;
        auto target=path.getChildFile(String(w)+"x"+String(h)+"-"+String(percent)+".png");
        auto image=ui.createComponentSnapshot(ui.getLocalBounds(),true,scale);
        FileOutputStream out(target);out.setPosition(0);out.truncate();
        if(!out.openedOk()||!PNGImageFormat().writeImageToStream(image,out))return 34;
        out.flush();
    }
    ui.toggle();if(!ui.cfg.bypass)return 35;
    ui.undoLast();if(ui.cfg.bypass)return 36;
    ui.list.shift(Eq,-1);if(ui.cfg.index(Eq)!=Eq-1)return 37;
    ui.removeFilter(Eq);if(ui.cfg.index(Eq)>=0)return 38;
    ui.undoLast();if(ui.cfg.index(Eq)<0)return 39;
    auto& a=ui.audio;a.dsp=std::make_unique<Engine>();a.cfg=Config{};a.cfg.bypass=true;
    a.clip.record();a.raw.fill(.123f);a.process();a.clip.record();a.process();
    if(a.clip.state!=Clip::Ready||a.clip.length!=1||a.clip.raw[0]!=a.clip.wet[0])return 40;
    a.visible=false;a.scope.clear();a.process();if(a.scope.available()!=0)return 41;
    // Measure only sample delay through the internal DSP with all effects enabled.
    a.cfg.bypass=false;a.cfg.enabled.fill(true);
    std::array<float,N*8> before{},after{};
    unsigned seed=765;
    for(int frame=0;frame<8;++frame) {
        for(int i=0;i<N;++i) {
            seed=seed*1664525u+1013904223u;
            before[frame*N+i]=a.raw[i]=float(int(seed>>16)-32768)*.000004f;
        }
        a.process();std::copy(a.result.begin(),a.result.end(),after.begin()+N*frame);
    }
    double best=0;int lag=-1;
    for(int offset=0;offset<2400;++offset){
        double corr=0,u=0,v=0;
        for(int i=0;i<1440;++i){
            double x=before[i],y=after[i+offset];
            corr+=x*y;u+=x*x;v+=y*y;
        }
        double confidence=std::abs(corr)/std::sqrt(u*v+1e-18);
        if(confidence>best){best=confidence;lag=offset;}
    }
    path.getChildFile("results.txt").replaceWithText("Session, undo, bypass, ordering, A/B, hidden rendering, geometry OK\nDSP only: lag samples="+String(lag)+" ms="+String(lag/48.,3)+" correlation="+String(best,4)+"\n");
    return lag<0||best<.20?42:0;
}
}
