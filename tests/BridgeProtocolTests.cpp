#include "BridgeProtocol.h"
#include <limits>
#include <iostream>
int main(){
    xm::bridge::Token token{};int port=0;
    if(!xm::bridge::pairing("12345:0123456789abcdef0123456789abcdef",port,token)||port!=12345)return 1;
    if(xm::bridge::pairing("80:0123456789abcdef0123456789abcdef",port,token))return 2;
    if(xm::bridge::pairing("12345:0123456789abcdef0123456789abcdeg",port,token))return 3;
    xm::bridge::Samples s{};s[0]=1.f;s[1]=-1.f;s[2]=std::numeric_limits<float>::quiet_NaN();
    const auto p=xm::bridge::encode(token,0x12345678,s);
    if(p[0]!='X'||p[36]!=0x78||p[39]!=0x12)return 4;
    if(p[40]!=0xff||p[41]!=0x7f||p[42]!=0||p[43]!=0x80||p[44]||p[45])return 5;
    std::cout<<"Loopback PCM protocol PASS\n";
}
