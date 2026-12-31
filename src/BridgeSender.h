#pragma once
#include "BridgeProtocol.h"
#include "Pipe.h"
#include <juce_core/juce_core.h>
#include <atomic>
#include <thread>
#include <chrono>
namespace xm {
class BridgeSender {
    struct Frame{std::uint32_t generation,sequence;bridge::Samples samples;};
    Pipe<Frame,32> queue;
    std::atomic<bool> running{false},acknowledged{false};
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free);
    std::atomic<std::uint32_t> generation{0};
    std::uint32_t sequence=0; // only audio callback
    std::thread worker;
public:
    ~BridgeSender(){stop();}
    bool active()const noexcept{return running.load();}
    bool connected()const noexcept{return acknowledged.load();}
    void stop(){
        running=false;
        acknowledged=false;
        if(worker.joinable())worker.join();
        acknowledged=false;
    }
    bool start(const juce::String& code){
        stop();
        int port=0;bridge::Token token{};
        if(!bridge::pairing(code.toStdString(),port,token))return false;
        const auto gen=++generation;
        running=true;
        try{
            worker=std::thread([this,port,token,gen]{
              try{
                juce::DatagramSocket socket(false);
                if(!socket.bindToPort(0,"127.0.0.1")){running=false;return;}
                const auto hello=bridge::control("XMH1",token), ack=bridge::control("XMK1",token);
                using clock=std::chrono::steady_clock;
                auto ping=clock::time_point{}, received=clock::time_point{};
                while(running.load()){
                    const auto now=clock::now();
                    if(now-ping>=std::chrono::milliseconds(250)){
                        if(socket.waitUntilReady(false,0)==1)
                            socket.write("127.0.0.1",port,hello.data(),int(hello.size()));
                        ping=now;
                    }
                    for(int n=0;n<8&&socket.waitUntilReady(true,0)==1;++n){
                        std::array<char,64> buffer{};juce::String peer;int sourcePort=0;
                        const int bytes=socket.read(buffer.data(),int(buffer.size()),false,peer,sourcePort);
                        if(bytes==int(ack.size())&&peer=="127.0.0.1"&&sourcePort==port&&
                           std::equal(ack.begin(),ack.end(),buffer.begin()))received=now;
                    }
                    const bool ready=received!=clock::time_point{}&&now-received<std::chrono::milliseconds(1000);
                    acknowledged=ready;
                    Frame frame{};
                    for(int n=0;n<31&&queue.pop(frame);++n){
                        if(!ready||frame.generation!=gen||socket.waitUntilReady(false,0)!=1)continue;
                        const auto packet=bridge::encode(token,frame.sequence,frame.samples);
                        socket.write("127.0.0.1",port,packet.data(),int(packet.size()));
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
              }catch(...){running=false;}
                acknowledged=false;
            });
        }catch(...){running=false;return false;}
        return true;
    }
    void publish(const bridge::Samples& samples) noexcept{
        const auto gen=generation.load(std::memory_order_relaxed);
        if(running.load(std::memory_order_relaxed)&&acknowledged.load(std::memory_order_relaxed))
            queue.push({gen,++sequence,samples});
    }
};
}
