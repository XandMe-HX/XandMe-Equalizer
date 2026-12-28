#include "DirectMicWin.h"
#include <filesystem>
#include <chrono>
#include <thread>
#include <iostream>
int main(int argc,char** argv){
    if(argc!=2&&argc!=3)return 1;
    const bool gainMode=argc==3;
    xm::direct::Mapping link;
    if(!link.open(std::filesystem::path(argv[1]).wstring().c_str(),0))return 2;
    xm::direct::Mapping duplicate;if(duplicate.open(std::filesystem::path(argv[1]).wstring().c_str(),0))return 3;
    auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    std::array<float,xm::direct::frames> x{};int count=0;
    while(std::chrono::steady_clock::now()<end){
        for(int i=0;i<4;++i){
            if(!link.pump.pull(x,xm::direct::tick()))break;
            // Constant source in the native fixture. Production uses the existing DSP.
            if(gainMode){for(auto& v:x)v*=2.f;}else{if(std::abs(x[0]-.125f)>.002f)return 4;x.fill(.25f);}if(!link.pump.push(x,xm::direct::tick()))return 5;
            ++count;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    link.close();std::cout<<"Native bridge blocks: "<<count<<"\n";
    return count>=150?0:6;
}
