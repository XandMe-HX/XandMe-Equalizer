#pragma once
#include "DirectMicWire.h"
namespace xm::direct {
uint64_t tick() noexcept;
struct Mapping {
    void* file=nullptr;void* map=nullptr;Ring* ring=nullptr;bool claimed=false;
    Pump pump;
    Mapping()=default;Mapping(const Mapping&)=delete;Mapping& operator=(const Mapping&)=delete;
    ~Mapping(){close();}
    bool open(const wchar_t* path,uint32_t target);
    void close();
};
}
