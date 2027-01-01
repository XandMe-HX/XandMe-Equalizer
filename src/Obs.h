#pragma once
#include "State.h"
namespace xm {
// Read an OBS scene collection as data only. Never pass a plugin path or a
// state chunk from a scene file to a DLL loader.
struct ObsPreset {
    Config cfg;
    StringArray effects,external,skipped;
    bool desktop=false;
    static bool bounded(const String& data){
        int depth=0;bool quoted=false,escape=false;
        auto cursor=data.getCharPointer();
        while(!cursor.isEmpty()){
            auto c=cursor.getAndAdvance();
            if(quoted){
                if(escape)escape=false;
                else if(c=='\\')escape=true;
                else if(c=='"')quoted=false;
            }else if(c=='"')quoted=true;
            else if(c=='['||c=='{'){if(++depth>64)return false;}
            else if(c==']'||c=='}'){if(--depth<0)return false;}
        }
        return !quoted&&depth==0;
    }
    static bool isMic(const var& src){
        return src["id"].toString().startsWith("wasapi_input_capture")&&!bool(src["muted"]);
    }
    bool parse(const String& data){
        if(data.isEmpty()||data.length()>8*1024*1024||!bounded(data))return false;
        var root;
        if(JSON::parse(data,root).failed()||!root.isObject())return false;
        var mic;
        for(int i=1;i<=6;++i){
            auto capture=root[Identifier("AuxAudioDevice"+String(i))];
            if(!mic.isObject()&&isMic(capture))mic=capture;
            auto playback=root[Identifier("DesktopAudioDevice"+String(i))];
            if(playback.isObject()&&!bool(playback["muted"]))desktop=true;
        }
        if(auto* sources=root["sources"].getArray())for(auto& src:*sources){
            if(!mic.isObject()&&isMic(src))mic=src;
            if(src["id"].toString().startsWith("wasapi_output_capture")&&!bool(src["muted"]))desktop=true;
        }
        if(!mic.isObject())return false;
        auto* filters=mic["filters"].getArray();
        if(!filters||filters->size()>128)return false;
        cfg=Config{};cfg.enabled.fill(false);cfg.count=0;
        for(auto& item:*filters){
            if(!item.isObject()||!bool(item.getProperty("enabled",true)))continue;
            auto kind=item["id"].toString();
            auto settings=item["settings"];
            auto number=[&](const char* name,float fallback){
                auto v=settings.getProperty(Identifier(name),fallback);
                if(!(v.isInt()||v.isInt64()||v.isDouble()))return fallback;
                float value=float(v);
                return std::isfinite(value)?value:fallback;
            };
            auto put=[&](Filter id,float v,String label){
                if(cfg.index(id)>=0){skipped.add(label+uiText(" (duplikat)"," (duplicate)"));return;}
                cfg.order[cfg.count++]=id;cfg.enabled[id]=true;
                cfg.value[id]=std::clamp(v,ranges[id].lo,ranges[id].hi);effects.add(label);
            };
            if(kind=="gain_filter")put(TrimGain,number("db",0),"Gain");
            else if(kind=="limiter_filter"){put(Limit,number("threshold",-6),"Limiter");cfg.limitRelease=std::clamp(number("release_time",60),5.f,500.f);}
            else if(kind=="noise_gate_filter"){
                if(cfg.index(Gate)>=0){skipped.add(uiText("Gate kedua","Second gate"));continue;}
                put(Gate,number("open_threshold",-26),"Noise gate");
                cfg.gateHysteresis=std::clamp(cfg.value[Gate]-number("close_threshold",-32),0.f,70.f);
                cfg.gateAttack=std::clamp(number("attack_time",25),1.f,1000.f);
                cfg.gateHold=std::clamp(number("hold_time",200),0.f,500.f);
                cfg.gateRelease=std::clamp(number("release_time",150),10.f,800.f);
            }else if(kind=="expander_filter"){
                put(Expander,number("threshold",-40),"Expander");
                cfg.expandRatio=std::clamp(number("ratio",2),1.f,8.f);
            }
            else if(kind.startsWith("noise_suppress_filter")&&settings["method"].toString()!="speex")
                put(Denoise,100,"RNNoise");
            else if(kind=="compressor_filter"){
                if(cfg.index(Comp)>=0){skipped.add(uiText("Kompresor kedua","Second compressor"));continue;}
                put(Comp,number("threshold",-18),uiText("Kompresor","Compressor"));
                cfg.ratio=std::clamp(number("ratio",10),1.f,12.f);
                cfg.attack=std::clamp(number("attack_time",6),1.f,100.f);
                cfg.release=std::clamp(number("release_time",60),20.f,1000.f);
            }else if(kind=="vst_filter"){
                auto name=settings["plugin_path"].toString().replaceCharacter('\\','/').fromLastOccurrenceOf("/",false,false);
                external.add(name.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._ -").substring(0,48));
            }else skipped.add(kind.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_").substring(0,36));
        }
        return valid(cfg);
    }
    String details(bool apply=true)const {
        String s=desktop?uiText("Audio desktop aktif di OBS. Matikan jika hanya ingin mic.\n\n","Desktop audio enabled in OBS. Disable it for mic only.\n\n"):"";
        s+=uiText("Bisa dipetakan ke XandMe\n","Available in XandMe\n")+(effects.isEmpty()?String(uiText("Tidak ada","None")):effects.joinIntoString(", "));
        if(!external.isEmpty())s+=uiText("\n\nEditor tetap di OBS\n","\n\nEditor stays in OBS\n")+external.joinIntoString("\n");
        if(!skipped.isEmpty())s+=uiText("\n\nDilewati\n","\n\nSkipped\n")+skipped.joinIntoString(", ");
        if(!apply)return s.substring(0,740)+uiText("\n\nSetelan XandMe tetap sama.","\n\nXandMe settings unchanged.");
        return s.substring(0,740)+uiText("\n\nGunakan satu rantai saja untuk menghindari efek ganda. Impor mengganti rantai aktif dan bisa diurungkan.","\n\nUse only one chain. Import replaces active filters and can be undone.");
    }
};
inline bool obsChecks(){
    ObsPreset p,q;
    return p.parse(R"obs({"DesktopAudioDevice1":{"id":"wasapi_output_capture","filters":[{"id":"compressor_filter"}]},"AuxAudioDevice1":{"id":"wasapi_input_capture","filters":[{"id":"gain_filter","settings":{"db":6}},{"id":"noise_suppress_filter","settings":{}},{"id":"expander_filter","settings":{"threshold":-48,"ratio":3}},{"id":"vst_filter","settings":{"plugin_path":"C:/Vst/ReaEQ.dll"}},{"id":"limiter_filter","settings":{"threshold":-3}}]}})obs")
        &&p.desktop&&p.cfg.count==4&&p.cfg.value[TrimGain]==6&&p.cfg.value[Expander]==-48&&p.cfg.expandRatio==3&&p.cfg.value[Limit]==-3
        &&p.cfg.index(Comp)<0&&p.external.size()==1&&p.external[0]=="ReaEQ.dll"
        &&!q.parse(R"obs({"sources":[{"id":"wasapi_output_capture","filters":[]}]})obs")
        &&!q.parse(String::repeatedString("[",80)+String::repeatedString("]",80));
}
}
