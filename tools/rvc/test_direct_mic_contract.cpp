#include "direct_mic_contract.h"
#include <limits>
#include <iostream>
using namespace xme::direct_mic;
int main(){
    Packet raw{Source::PhysicalCapture,7,20,{}};
    raw.samples.fill(.1f);
    Packet processed{Source::ProcessedMic,7,20,{}};
    processed.samples.fill(.2f);
    Block out{};
    if(render(raw,&processed,7,true,false,out)!=Result::Processed || out[0]!=.2f)return 1;
    if(render(raw,&processed,7,false,false,out)!=Result::Dry || out[0]!=.1f)return 2;
    for(auto source:{Source::Desktop,Source::Assistant,Source::PhysicalCapture}){
        processed.source=source;
        if(render(raw,&processed,7,true,true,out)!=Result::Muted||out[0]!=0)return 3;
    }
    processed.source=Source::ProcessedMic;
    processed.generation=6;
    if(render(raw,&processed,7,true,true,out)!=Result::Muted)return 4;
    processed.generation=7;processed.sequence=19;
    if(render(raw,&processed,7,true,false,out)!=Result::Dry)return 5;
    processed.sequence=20;processed.samples[200]=std::numeric_limits<float>::quiet_NaN();
    if(render(raw,&processed,7,true,true,out)!=Result::Muted)return 6;
    raw.source=Source::Desktop;
    if(render(raw,nullptr,7,false,false,out)!=Result::Muted)return 7;
    raw.source=Source::PhysicalCapture;raw.samples[0]=std::numeric_limits<float>::infinity();
    if(render(raw,nullptr,7,false,false,out)!=Result::Muted)return 8;
    std::cout<<"Direct Mic isolated contract: 10 checks passed\n";
}
