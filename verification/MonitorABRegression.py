"""Run the existing monitor regression on a C++ compiler without JUCE/hardware.
Uses the production Clip/Listener definitions, exact host check expressions,
and stub callback signatures only. Not a WASAPI or concurrency test.
Run from any directory: python3 verification/MonitorABRegression.py.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
audio = (ROOT / "src/Audio.h").read_text(encoding="utf-8")
checks = (ROOT / "src/Checks.h").read_text(encoding="utf-8")
prefix = r'''
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
#include <atomic>
#include "Pipe.h"
#include "MonitorClock.h"
namespace xm {
constexpr int N=480;
using Block=std::array<float,N>;
using String=const char*;
struct AudioIODevice {double getCurrentSampleRate() {return 48000.;}};
struct AudioIODeviceCallbackContext {};
struct AudioIODeviceCallback {
    virtual ~AudioIODeviceCallback()=default;
    virtual void audioDeviceAboutToStart(AudioIODevice*)=0;
    virtual void audioDeviceStopped()=0;
    virtual void audioDeviceError(const String&)=0;
    virtual void audioDeviceIOCallbackWithContext(const float*const*,int,float*const*,int,int,const AudioIODeviceCallbackContext&)=0;
};
'''
structs = audio[audio.index("struct Clip {"):audio.index("inline bool cableName")]
tests = checks[checks.index("    std::array<float,N> monitorL"):checks.index("    // Mute and full-volume bounds")]
body = r'''
}
int main(){
    using namespace xm;
    struct {Clip clip; Listener listen{clip}; Block raw{};} a;
    a.raw.fill(.123f);
    a.clip.record();a.clip.capture(a.raw,a.raw);
    a.clip.record();a.clip.capture(a.raw,a.raw);
'''
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "check.cpp"
    binary = Path(tmp) / "check"
    source.write_text(prefix + structs + body + tests + "\nreturn 0;\n}\n")
    subprocess.run(["g++", "-std=c++20", "-O2", "-I" + str(ROOT / "src"), str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: A/B play, switch, stop, and independent monitor FIFO (stub device)")
