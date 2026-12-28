#pragma once
#include "Audio.h"
#include <deque>
namespace xm {
struct Recall {String name,uid;MemoryBlock state;String localPath;};
struct Session {
    Config cfg=preset(0);
    std::array<Recall,plugins> saved;
    String mic,cable,headphones,micId,cableId,headphonesId;
    std::array<String,Max> labels{};
    int monitorKey='M',findKey='K',bypassKey='B';
    int motion=1,monitorVolume=20;
    bool closeToTray=false,directMic=false;
    bool english=false,rawMonitor=false,followSystem=false;
    bool guided=false,light=false,pet=true,clicks=false;
    String encode(bool local) const {
        XmlElement root("XANDME");
        root.setAttribute("schema",5);
        root.setAttribute("holdMs",cfg.gateHold);root.setAttribute("closeMs",cfg.gateRelease);
        root.setAttribute("limitMs",cfg.limitRelease);root.setAttribute("expand",cfg.expandRatio);
        root.setAttribute("delayMs",cfg.echoDelay);root.setAttribute("feedback",cfg.echoFeedback);
        if(local) {
            root.setAttribute("bypassKey",bypassKey);root.setAttribute("monitorVolume",monitorVolume);root.setAttribute("closeToTray",int(closeToTray));
            root.setAttribute("monitorKey",monitorKey);root.setAttribute("findKey",findKey);
            root.setAttribute("english",int(english));root.setAttribute("directMic",int(directMic));
            root.setAttribute("motion",motion);root.setAttribute("rawMonitor",int(rawMonitor));root.setAttribute("system",int(followSystem));
            root.setAttribute("pet",int(pet));root.setAttribute("clicks",int(clicks));root.setAttribute("light",int(light));root.setAttribute("mic",mic);root.setAttribute("cable",cable);
            root.setAttribute("micId",micId);root.setAttribute("cableId",cableId);root.setAttribute("headphonesId",headphonesId);
            root.setAttribute("headphones",headphones);root.setAttribute("guide",int(guided));
        }
        root.setAttribute("ratio",cfg.ratio);root.setAttribute("attack",cfg.attack);
        root.setAttribute("release",cfg.release);root.setAttribute("bypass",int(cfg.bypass));
        for(const auto& b:cfg.bands) {
            auto* e=root.createNewChildElement("B");
            e->setAttribute("hz",b.hz);e->setAttribute("gain",b.gain);e->setAttribute("q",b.q);
        }
        for(int i=0;i<cfg.count;++i) {
            int id=cfg.order[i];
            auto* e=root.createNewChildElement("F");
            if(labels[id].isNotEmpty())e->setAttribute("label",labels[id]);
            e->setAttribute("id",id);if(id>=KindCount&&id<Builtins)e->setAttribute("kind",cfg.kind(id));e->setAttribute("active",int(cfg.enabled[id]));
            e->setAttribute("v",cfg.value[id]);
            if(id>=KindCount&&id<Builtins){
                auto a=cfg.advanced(id);
                for(int j=0;j<9;++j)e->setAttribute("a"+String(j),a.values[j]);
                for(int j=0;j<10;++j){e->setAttribute("f"+String(j),a.bands[j].hz);e->setAttribute("g"+String(j),a.bands[j].gain);e->setAttribute("q"+String(j),a.bands[j].q);}
            }
            if(cfg.kind(id)==Eq3){auto g=cfg.eq3Gain[cfg.eq3Slot(id)];e->setAttribute("low",g[0]);e->setAttribute("mid",g[1]);e->setAttribute("high",g[2]);}
            if(id>=Builtins){
                const auto& s=saved[id-Builtins];
                e->setAttribute("uid",s.uid);e->setAttribute("name",s.name);
                e->setAttribute("data",s.state.toBase64Encoding());
                if(local&&s.localPath.isNotEmpty())e->setAttribute("localPath",s.localPath);
            }
        }
        return root.toString();
    }
    bool decode(const String& xml,bool local) {
        if(xml.length()>12*1024*1024||xml.contains("<!")||xml.retainCharacters("<").length()>64)return false;
        auto root=parseXML(xml);
        if(!root||!root->hasTagName("XANDME"))return false;
        bool legacy=root->getStringAttribute("schema")=="1";
        bool v2=root->getStringAttribute("schema")=="2";
        bool v3=root->getStringAttribute("schema")=="3";
        bool v4=root->getStringAttribute("schema")=="4";
        if(!legacy&&!v2&&!v3&&!v4&&root->getStringAttribute("schema")!="5")return false;
        Session next;next.directMic=directMic;next.bypassKey=bypassKey;next.monitorVolume=monitorVolume;next.closeToTray=closeToTray;next.monitorKey=monitorKey;next.findKey=findKey;next.english=english;next.motion=motion;next.rawMonitor=rawMonitor;next.followSystem=followSystem;next.pet=pet;next.clicks=clicks;
        if(local){
            next.bypassKey=root->getIntAttribute("bypassKey",'B');if(next.bypassKey<'A'||next.bypassKey>'Z')next.bypassKey='B';
            next.monitorVolume=std::clamp(root->getIntAttribute("monitorVolume",20),0,100);next.closeToTray=root->getBoolAttribute("closeToTray");
            next.monitorKey=root->getIntAttribute("monitorKey",'M');next.findKey=root->getIntAttribute("findKey",'K');
            if(!(next.monitorKey=='M'||next.monitorKey=='L'||next.monitorKey=='J'))next.monitorKey='M';
            if(!(next.findKey=='K'||next.findKey=='F'||next.findKey=='G'))next.findKey='K';
            next.directMic=root->getBoolAttribute("directMic");next.english=root->getBoolAttribute("english");next.motion=std::clamp(root->getIntAttribute("motion",1),0,2);
            next.rawMonitor=root->getBoolAttribute("rawMonitor");next.followSystem=root->getBoolAttribute("system");
            next.pet=root->getBoolAttribute("pet",true);next.clicks=root->getBoolAttribute("clicks",false);next.light=root->getBoolAttribute("light");next.mic=root->getStringAttribute("mic");next.cable=root->getStringAttribute("cable");
            next.micId=root->getStringAttribute("micId").substring(0,1024);next.cableId=root->getStringAttribute("cableId").substring(0,1024);if(next.directMic){next.cable.clear();next.cableId.clear();}next.headphonesId=root->getStringAttribute("headphonesId").substring(0,1024);
            next.headphones=root->getStringAttribute("headphones");next.guided=root->getBoolAttribute("guide");
        }else{next.light=light;next.mic=mic;next.cable=cable;next.headphones=headphones;next.micId=micId;next.cableId=cableId;next.headphonesId=headphonesId;next.guided=guided;}
        auto& c=next.cfg;
        auto number=[](const XmlElement& e,const String& name)->float{
            String s=e.getStringAttribute(name).trim();
            if(s.isEmpty()||s.length()>32||!s.containsOnly("0123456789-+.Ee"))return NAN;
            const char* begin=s.toRawUTF8();char* end=nullptr;
            float n=std::strtof(begin,&end);
            return end!=begin&&*end==0?n:NAN;
        };
        c.ratio=number(*root,"ratio");c.attack=number(*root,"attack");c.release=number(*root,"release");
        if(!legacy){
            c.gateHold=number(*root,"holdMs");c.gateRelease=number(*root,"closeMs");
            c.limitRelease=number(*root,"limitMs");c.expandRatio=number(*root,"expand");
            c.echoDelay=number(*root,"delayMs");c.echoFeedback=number(*root,"feedback");
        }
        c.bypass=root->getBoolAttribute("bypass");c.count=0;int nb=0;
        for(auto* e:root->getChildIterator()) {
            if(e->hasTagName("B")&&nb<10){
                c.bands[nb++]={number(*e,"hz"),number(*e,"gain"),number(*e,"q")};
            }else if(e->hasTagName("F")&&c.count<Max){
                int id=e->getIntAttribute("id",-1);
                if(id<0||id>=Max||e->getStringAttribute("id")!=String(id))return false;
                if(legacy&&id>=10){if(id>=10+plugins)return false;id+=Builtins-10;}
                else if(v2&&id>=13){if(id>=13+plugins)return false;id+=Builtins-13;}
                else if(v3&&id>=17){if(id>=17+plugins)return false;id+=Builtins-17;}
                if(id>=KindCount&&id<Builtins){c.duplicateKinds[id-KindCount]=e->getIntAttribute("kind",-1);++c.generation[id-KindCount];
                    if(!legacy&&!v2&&!v3&&!v4){
                        auto& a=c.duplicateAdvanced[id-KindCount];
                        for(int j=0;j<9;++j)a.values[j]=number(*e,"a"+String(j));
                        for(int j=0;j<10;++j)a.bands[j]={number(*e,"f"+String(j)),number(*e,"g"+String(j)),number(*e,"q"+String(j))};
                    }
                }
                next.labels[id]=e->getStringAttribute("label").removeCharacters("\r\n\t").trim().substring(0,32);
                c.order[c.count++]=id;c.enabled[id]=e->getBoolAttribute("active");c.value[id]=number(*e,"v");
                if(c.kind(id)==Eq3&&e->hasAttribute("low"))c.eq3Gain[c.eq3Slot(id)]={number(*e,"low"),number(*e,"mid"),number(*e,"high")};
                if(id>=Builtins){
                    auto& s=next.saved[id-Builtins];
                    s.name=e->getStringAttribute("name");s.uid=e->getStringAttribute("uid");
                    if(local){
                        auto path=e->getStringAttribute("localPath");
                        if(path.length()<=4096&&File::isAbsolutePath(path)&&!path.startsWith("\\")){
                            File f(path);if(f.hasFileExtension("vst3"))s.localPath=f.getFullPathName();
                        }
                    }
                    String state=e->getStringAttribute("data");
                    if(s.uid.isEmpty()||s.uid.length()>1024||s.name.length()>256||!state.containsChar('.'))return false;
                    auto prefix=state.upToFirstOccurrenceOf(".",false,false);
                    if(prefix.length()>7 || !prefix.containsOnly("0123456789")||prefix.getIntValue()>1024*1024)return false;
                    if(!s.state.fromBase64Encoding(state)||s.state.toBase64Encoding()!=state)return false;
                    c.value[id]=0;
                }
            }else return false;
        }
        if(legacy||v2||v3||v4)for(int i=KindCount;i<Builtins;++i)if(c.index(i)>=0)c.setAdvanced(i,c.advanced(0));
        if(nb!=10||!valid(c))return false;
        *this=std::move(next);return true;
    }
    bool load(const File& f,bool local){
        if(!f.existsAsFile()||f.getSize()>12*1024*1024)return false;
        return decode(f.loadFileAsString(),local);
    }
    bool save(File f,bool local) const {
        if(!local&&(!f.hasFileExtension("xmeq")||f.isAChildOf(home())||f.isAChildOf(executable().getParentDirectory())))return false;
        return f.replaceWithText(encode(local),false,false,"\n");
    }
    static File settings(){return home().getChildFile("session.xml");}
};
inline bool stateChecks(){
    Session a,b; a.cfg=preset(2);a.cfg.bands[5].gain=4.5f;a.mic="private name";a.micId="private endpoint";
    a.cfg.order[a.cfg.count++]=Builtins;a.saved[0]={"Example","Plugin-test",MemoryBlock("test",4),"C:\\Plugins\\Example.vst3"};
    if(a.encode(false).contains("localPath")||!b.decode(a.encode(false),false)||b.saved[0].localPath.isNotEmpty()||b.mic.isNotEmpty()||b.micId.isNotEmpty()||b.cfg.bands[5].gain!=4.5f||b.saved[0].state!=a.saved[0].state)return false;
    if(!b.decode(a.encode(true),false)||b.saved[0].localPath.isNotEmpty())return false;
    a.directMic=true;a.bypassKey='H';a.monitorVolume=87;a.closeToTray=true;a.monitorKey='L';a.findKey='F';a.labels[Eq]="Studio";a.english=true;a.rawMonitor=true;a.motion=2;a.cfg.echoDelay=220;a.cfg.gateHold=180;a.light=true;
    if(!b.decode(a.encode(true),true)||b.saved[0].localPath!=a.saved[0].localPath||!b.directMic||b.micId!="private endpoint"||b.bypassKey!='H'||b.monitorVolume!=87||!b.closeToTray||b.monitorKey!='L'||b.findKey!='F'||b.labels[Eq]!="Studio"||!b.english||!b.rawMonitor||b.motion!=2||!b.light||b.cfg.echoDelay!=220||b.cfg.gateHold!=180)return false;
    Session old;
    old.cfg.count=1;old.cfg.order[0]=Builtins;old.saved[0]=a.saved[0];
    auto xml=old.encode(false).replace("schema=\"5\"","schema=\"2\"").replace("id=\""+String(Builtins)+"\"","id=\"13\"");
    if(!b.decode(xml,false)||b.cfg.order[0]!=Builtins||b.saved[0].uid!="Plugin-test")return false;
    old.cfg=Config{};old.cfg.value[TrimGain]=3;
    const int dup=old.cfg.duplicate(TrimGain);old.cfg.value[dup]=6;old.cfg.duplicateAdvanced[dup-KindCount].values[0]=7;old.cfg.duplicateAdvanced[dup-KindCount].bands[0].gain=3;
    if(!b.decode(old.encode(false),false)||b.cfg.kind(dup)!=TrimGain||b.cfg.value[dup]!=6||b.cfg.value[TrimGain]!=3||b.cfg.advanced(dup).values[0]!=7||b.cfg.advanced(dup).bands[0].gain!=3)return false;
    a.cfg.echoFeedback=90;if(b.decode(a.encode(true),true))return false;a.cfg.echoFeedback=20;
    return !b.decode("<!DOCTYPE foo><foo/>",false)&&!b.decode("<XANDME schema=\"1\"/>",false)
        &&!b.decode(a.encode(false).replace("4.5","NaN"),false);
}
}
