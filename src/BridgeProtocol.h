#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <cstring>
namespace xm::bridge {
using Token=std::array<char,32>;
using Samples=std::array<float,480>;
using Packet=std::array<unsigned char,1000>;
inline bool pairing(const std::string& text,int& port,Token& token) {
    auto sep=text.find(':');
    if(sep==std::string::npos||sep<1||sep>5||text.size()!=sep+33)return false;
    int value=0;
    for(size_t i=0;i<sep;++i){char c=text[i];if(c<'0'||c>'9')return false;value=value*10+c-'0';}
    if(value<1024||value>65535)return false;
    for(size_t i=0;i<32;++i){char c=text[sep+1+i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;token[i]=c;}
    port=value;return true;
}
inline std::array<char,36> control(const char* tag,const Token& token) {
    std::array<char,36> out{};
    std::memcpy(out.data(),tag,4);std::copy(token.begin(),token.end(),out.begin()+4);return out;
}
inline Packet encode(const Token& token,std::uint32_t seq,const Samples& samples) noexcept {
    Packet out{};
    std::memcpy(out.data(),"XMA1",4);std::memcpy(out.data()+4,token.data(),32);
    for(int i=0;i<4;++i)out[36+i]=static_cast<unsigned char>(seq>>(8*i));
    for(size_t i=0;i<samples.size();++i){
        const float x=std::isfinite(samples[i])?std::clamp(samples[i],-1.f,1.f):0.f;
        const auto q=static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(x*(x<0?32768.f:32767.f))));
        out[40+2*i]=static_cast<unsigned char>(q);out[41+2*i]=static_cast<unsigned char>(q>>8);
    }
    return out;
}
}
