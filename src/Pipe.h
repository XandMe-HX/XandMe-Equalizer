#pragma once
#include <array>
#include <atomic>
#include <cstddef>

namespace xm {
// Exactly one writer, exactly one reader. Clear only with both stopped.
template<typename T, unsigned Size> class Pipe {
    static_assert(Size>=2 && std::atomic<unsigned>::is_always_lock_free);
    alignas(64) std::atomic<unsigned> in{0};
    alignas(64) std::atomic<unsigned> out{0};
    std::array<T,Size> data{};
public:
    bool push(const T& item) noexcept {
        const auto pos=in.load(std::memory_order_relaxed);
        const auto next=(pos+1)%Size;
        if(next==out.load(std::memory_order_acquire)) return false;
        data[pos]=item;
        in.store(next,std::memory_order_release);
        return true;
    }
    bool pop(T& item) noexcept {
        const auto pos=out.load(std::memory_order_relaxed);
        if(pos==in.load(std::memory_order_acquire)) return false;
        item=data[pos];
        out.store((pos+1)%Size,std::memory_order_release);
        return true;
    }
    unsigned available() const noexcept {
        return (in.load(std::memory_order_acquire)+Size-out.load(std::memory_order_relaxed))%Size;
    }
    void clear() noexcept { in=0; out=0; }
};
}
