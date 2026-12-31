#pragma once
#include <array>
#include <cmath>
#include <cstdint>
namespace xme::direct_mic {
// Isolated host contract only. The APO/IPC transport must authenticate its producer.
// No Windows registry changes, heap allocations or operating-system calls here.
constexpr std::size_t frames=480;
using Block=std::array<float,frames>;
enum class Source { PhysicalCapture, ProcessedMic, Desktop, Assistant };
enum class Result { Processed, Dry, Muted };
struct Packet {
    Source source;
    std::uint64_t generation,sequence;
    Block samples;
};
inline bool valid(const Block& b) noexcept {
    for(float v:b) if(!std::isfinite(v)||std::abs(v)>1.0f)return false;
    return true;
}
inline Result render(const Packet& raw,const Packet* processed,std::uint64_t generation,
                     bool enabled,bool private_voice,Block& output) noexcept {
    output.fill(0);
    if(raw.source!=Source::PhysicalCapture || raw.generation!=generation || !valid(raw.samples))
        return Result::Muted;
    if(enabled && processed && processed->source==Source::ProcessedMic &&
       processed->generation==generation && processed->sequence==raw.sequence && valid(processed->samples)) {
        output=processed->samples;
        return Result::Processed;
    }
    if(private_voice)return Result::Muted; // No involuntary original voice fallback.
    output=raw.samples;
    return Result::Dry;
}
}
