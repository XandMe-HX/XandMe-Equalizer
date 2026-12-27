#pragma once
#include "Dsp.h"
#include "Pipe.h"
#include <atomic>
#include <cstdint>
#include <cstddef>
namespace xm {
// X64 Windows shared memory: no pointers, heap objects, locks or handles in the wire layout.
struct PluginPacket {uint64_t sequence=0;Block samples{};bool processed=false;};
struct PluginExchange {
    static constexpr unsigned metadataLimit=65536,stateLimit=1024*1024;
    std::atomic<unsigned> status{0},commands{0},revision{0},editorStatus{0},latencySamples{0};
    unsigned initialSize=0,metadataSize=0,stateSize=0;
    std::array<char,metadataLimit> metadata{};
    std::array<std::byte,stateLimit> state{};
    Pipe<PluginPacket,8> input,output;
};
static_assert(std::atomic<unsigned>::is_always_lock_free);
struct PluginTransport {
    void* map=nullptr;
    PluginExchange* exchange=nullptr;
    void* process=nullptr;
    void* job=nullptr;
    PluginTransport()=default;
    PluginTransport(const PluginTransport&)=delete;
    PluginTransport& operator=(const PluginTransport&)=delete;
    ~PluginTransport();
    bool create(const wchar_t* token);
    bool open(const wchar_t* token);
    bool launch(const wchar_t* token);
    bool alive() const;
    void terminateForTest();
    void close();
};
// One-block, bounded pipeline. A late/crashed worker returns aligned dry audio.
struct PluginPipeline {
    uint64_t next=1;
    bool pending=false;
    Block dry{};
    unsigned missed=0;
    void suspend() noexcept {pending=false;}
    void run(PluginExchange& exchange,Block& signal,bool alive) noexcept {
        PluginPacket sent{next,signal},received;
        bool wet=false;
        for(int i=0;i<7&&exchange.output.pop(received);++i)
            if(pending&&received.sequence==next-1&&received.processed){signal=received.samples;wet=true;}
        if(!pending)signal.fill(0);
        else if(!wet){signal=dry;++missed;}
        dry=sent.samples;pending=true;
        if(alive)exchange.input.push(sent);
        ++next;
    }
};
}
